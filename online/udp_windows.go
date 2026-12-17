package main

import (
	"errors"
	"net"
	"net/netip"
	"os"
	"sync"
	"syscall"
	"time"
	"unsafe"
)

// Wine currently rejects the optional SIO_UDP_NETRESET ioctl in Go's
// net.ListenUDP. Only on WSAEOPNOTSUPP, fall back to synchronous WinSock
// datagrams. Reads still run on dedicated goroutines outside the game.
func init() {
	normal := listen
	listen = func(a *net.UDPAddr) (socket, error) {
		conn, err := normal(a)
		if !errors.Is(err, syscall.Errno(10045)) {
			return conn, err
		}
		fd, err := syscall.Socket(syscall.AF_INET, syscall.SOCK_DGRAM, syscall.IPPROTO_UDP)
		if err != nil {
			return nil, err
		}
		syscall.CloseOnExec(fd)
		var bind syscall.SockaddrInet4
		if a != nil {
			bind.Port = a.Port
			copy(bind.Addr[:], a.IP.To4())
		}
		if err = syscall.Bind(fd, &bind); err != nil {
			syscall.Closesocket(fd)
			return nil, err
		}
		addr, err := syscall.Getsockname(fd)
		if err != nil {
			syscall.Closesocket(fd)
			return nil, err
		}
		ip := addr.(*syscall.SockaddrInet4)
		s := &winSocket{fd: fd, addr: &net.UDPAddr{IP: ip.Addr[:], Port: ip.Port}}
		// Bound read duration so Close can safely retire the descriptor.
		if err = syscall.SetsockoptInt(fd, syscall.SOL_SOCKET, 0x1006, 300); err != nil {
			s.Close()
			return nil, err
		}
		return s, nil
	}
}

type winSocket struct {
	sync.RWMutex
	fd   syscall.Handle
	addr *net.UDPAddr
}

func (s *winSocket) LocalAddr() net.Addr { return s.addr }

// The server requests a one-second tick for expiring leases. The fallback
// already wakes at 300ms intervals and uses the same monotonic lease clock.
func (s *winSocket) SetReadDeadline(time.Time) error { return nil }
func (s *winSocket) Close() error {
	s.Lock()
	defer s.Unlock()
	if s.fd == syscall.InvalidHandle {
		return net.ErrClosed
	}
	err := syscall.Closesocket(s.fd)
	s.fd = syscall.InvalidHandle
	return err
}
func (s *winSocket) ReadFromUDPAddrPort(data []byte) (int, netip.AddrPort, error) {
	s.RLock()
	defer s.RUnlock()
	var zero netip.AddrPort
	if s.fd == syscall.InvalidHandle {
		return 0, zero, net.ErrClosed
	}
	var from syscall.RawSockaddrAny
	size := int32(unsafe.Sizeof(from))
	buf := syscall.WSABuf{Len: uint32(len(data)), Buf: &data[0]}
	var n, flags uint32
	err := syscall.WSARecvFrom(s.fd, &buf, 1, &n, &flags, &from, &size, nil, nil)
	switch err {
	case syscall.Errno(10060):
		return 0, zero, os.ErrDeadlineExceeded
	case syscall.Errno(10040), syscall.Errno(10054), syscall.Errno(10052):
		// Drop oversized packets and ICMP notifications.
		return 0, zero, nil
	case nil:
	default:
		return 0, zero, err
	}
	raw, err := from.Sockaddr()
	if err != nil {
		return 0, zero, err
	}
	addr := raw.(*syscall.SockaddrInet4)
	return int(n), netip.AddrPortFrom(netip.AddrFrom4(addr.Addr), uint16(addr.Port)), nil
}
func (s *winSocket) WriteToUDPAddrPort(data []byte, to netip.AddrPort) (int, error) {
	s.RLock()
	defer s.RUnlock()
	if s.fd == syscall.InvalidHandle {
		return 0, net.ErrClosed
	}
	buf := syscall.WSABuf{Len: uint32(len(data)), Buf: &data[0]}
	dest := &syscall.SockaddrInet4{Port: int(to.Port()), Addr: to.Addr().As4()}
	var n uint32
	err := syscall.WSASendto(s.fd, &buf, 1, &n, 0, dest, nil, nil)
	return int(n), err
}
