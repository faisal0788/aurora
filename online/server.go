package main

import (
	"context"
	"crypto/hmac"
	"fmt"
	"net"
	"net/netip"
	"time"
)

const lease = 20 * time.Second
const (
	hostFlag  byte = 1
	relayFlag byte = 2
)

type member struct {
	addr  netip.AddrPort
	key   id
	slot  byte
	flags byte
	last  time.Time
	room  *room
}
type room [players]*member
type budget struct {
	second int64
	count  int
}
type server struct {
	secret id
	limit  int
	rooms  map[id]*room
	byAddr map[netip.AddrPort]*member
	rates  map[netip.Addr]budget
	nextGC time.Time
	write  func([]byte, netip.AddrPort)
}

func newServer(limit int, write func([]byte, netip.AddrPort)) *server {
	return &server{randomID(), limit, make(map[id]*room), make(map[netip.AddrPort]*member), make(map[netip.Addr]budget), time.Time{}, write}
}
func (s *server) remove(m *member) {
	m.room[m.slot-1] = nil
	delete(s.byAddr, m.addr)
}
func (s *server) sweep(now time.Time) {
	if now.Before(s.nextGC) {
		return
	}
	s.nextGC = now.Add(time.Second)
	for k, r := range s.rooms {
		used := false
		for _, m := range r {
			if m == nil {
				continue
			}
			if now.Sub(m.last) > lease {
				s.remove(m)
			} else {
				used = true
			}
		}
		if !used {
			delete(s.rooms, k)
		}
	}
	for k, v := range s.rates {
		if v.second < now.Unix()-1 {
			delete(s.rates, k)
		}
	}
}
func (s *server) cookie(addr netip.AddrPort, client id, interval int64) []byte {
	return mac(s.secret, []byte(addr.String()), client[:], be.AppendUint64(nil, uint64(interval)))[:16]
}
func (s *server) handle(now time.Time, addr netip.AddrPort, b []byte) {
	s.sweep(now)
	if !addr.Addr().Is4() || addr.Port() == 0 || len(b) < 5 || len(b) > maxPacket || string(b[:4]) != version {
		return
	}
	// Bound state and egress even when hit with invalid source addresses.
	ip := addr.Addr()
	v, ok := s.rates[ip]
	if !ok && len(s.rates) >= 8192 {
		return
	}
	if v.second != now.Unix() {
		v = budget{second: now.Unix()}
	}
	if v.count >= 1600 {
		return
	}
	v.count++
	s.rates[ip] = v
	m := s.byAddr[addr]
	if b[4] == packet {
		if m == nil || len(b) < header+17 || m.key != id(b[5:]) {
			return
		}
		for _, p := range m.room {
			if p != nil && p != m && p.key == id(b[21:]) {
				s.write(b, p.addr)
				return
			}
		}
		return
	}
	// A stateless address challenge precedes allocation or any larger reply.
	if len(b) < 37 {
		return
	}
	cid := id(b[5:])
	epoch := now.Unix() / 30
	if b[4] == hello && len(b) == 37 {
		s.write(msg(challenge, b[21:], s.cookie(addr, cid, epoch)), addr)
		return
	}
	if (b[4] != register && b[4] != leave) || len(b) != 70 {
		return
	}
	token := b[21:37]
	if !hmac.Equal(token, s.cookie(addr, cid, epoch)) && !hmac.Equal(token, s.cookie(addr, cid, epoch-1)) {
		return
	}
	rid := id(b[37:])
	request := b[53:69]
	flags := b[69]
	if flags > 3 {
		return
	}
	r := s.rooms[rid]
	if b[4] == leave {
		if m != nil && m.key == cid && m.room == r {
			s.remove(m)
		}
		return
	}
	deny := func(reason string) { s.write(msg(refused, request, []byte(reason)), addr) }
	if m != nil && (m.room != r || m.key != cid || m.flags != flags) {
		deny("address already active")
		return
	}
	if r == nil {
		if flags&hostFlag == 0 {
			deny("room unavailable, check the code and server")
			return
		}
		if len(s.rooms) >= s.limit {
			deny("server at capacity")
			return
		}
		r = &room{}
		s.rooms[rid] = r
	}
	if m == nil {
		slot := -1
		for i, p := range r {
			if p != nil && p.key == cid {
				deny("session already active")
				return
			}
			if p == nil && slot < 0 && (i == 0) == (flags&hostFlag != 0) {
				slot = i
			}
		}
		if slot < 0 {
			deny("room full or already hosted")
			return
		}
		m = &member{addr, cid, byte(slot + 1), flags, now, r}
		r[slot] = m
		s.byAddr[addr] = m
	}
	m.last = now
	resp := msg(welcome, request, []byte{m.slot})
	for _, p := range r {
		if p == nil || p == m {
			continue
		}
		resp = append(resp, p.slot)
		resp = append(resp, p.key[:]...)
		var address [4]byte
		var port uint16
		if (m.flags|p.flags)&relayFlag == 0 {
			address = p.addr.Addr().As4()
			port = p.addr.Port()
		}
		resp = append(resp, address[:]...)
		resp = be.AppendUint16(resp, port)
	}
	s.write(resp, addr)
}
func serve(ctx context.Context, address string, limit int) error {
	if limit < 1 || limit > 4096 {
		return fmt.Errorf("choose a room limit between 1 and 4096")
	}
	a, err := net.ResolveUDPAddr("udp4", address)
	if err != nil {
		return err
	}
	conn, err := listen(a)
	if err != nil {
		return err
	}
	defer conn.Close()
	fmt.Println("Aurora Preview 13 listening on UDP", conn.LocalAddr())
	s := newServer(limit, func(b []byte, to netip.AddrPort) { conn.WriteToUDPAddrPort(b, to) })
	buf := make([]byte, maxPacket+1)
	for {
		if ctx.Err() != nil {
			return nil
		}
		if err := conn.SetReadDeadline(time.Now().Add(time.Second)); err != nil {
			return err
		}
		n, from, e := conn.ReadFromUDPAddrPort(buf)
		if e != nil {
			if err, ok := e.(net.Error); ok && err.Timeout() {
				s.sweep(time.Now())
				continue
			}
			if !from.IsValid() {
				return e
			}
			continue
		}
		s.handle(time.Now(), from, buf[:n])
	}
}
