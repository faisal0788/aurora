package main

import (
	"net"
	"net/netip"
	"time"
)

type socket interface {
	LocalAddr() net.Addr
	Close() error
	ReadFromUDPAddrPort([]byte) (int, netip.AddrPort, error)
	WriteToUDPAddrPort([]byte, netip.AddrPort) (int, error)
	SetReadDeadline(time.Time) error
}

var listen = func(a *net.UDPAddr) (socket, error) { return net.ListenUDP("udp4", a) }
