package main

import (
	"context"
	"encoding/binary"
	"errors"
	"fmt"
	"net"
	"net/netip"
	"time"
)

const (
	bindLocal byte = iota
	dataLocal
	hashLocal
	closeLocal
	statusLocal
)
const (
	period   = 400 * time.Millisecond
	failover = 4 * period
)

type sample struct {
	tick   uint32
	digest uint64
}
type saved struct {
	when time.Time
	data []byte
}
type peer struct {
	*link
	addr   netip.AddrPort
	probes [2]map[uint64]time.Time
	last   [2]time.Time
	rtt    [2]time.Duration
	direct bool
	backup []saved
	checks [16]sample
}
type status struct {
	Slot, Peers, Direct, Relayed, Ping, Checks int
	Warning                                    string
}
type client struct {
	// Never reset a counter or replay window if the server restarts,
	// expires a lease or moves an existing identity to another slot.
	links                              map[id]*link
	key, cid, localID, request, cookie id
	flags, slot                        byte
	hub, local                         netip.AddrPort
	send, deliver                      func([]byte, netip.AddrPort)
	peers                              [players + 1]*peer
	lastHub, lastCookie, lastRequest   time.Time
	state                              status
	checks                             [16]sample
	lastTick                           uint32
	mismatch                           bool
}

func (c *client) requestRoom(now time.Time, kind byte) {
	c.request = randomID()
	c.lastRequest = now
	if kind == register && now.Sub(c.lastCookie) > 15*time.Second {
		c.send(msg(hello, c.cid[:], c.request[:]), c.hub)
		return
	}
	r := roomID(c.key)
	c.send(msg(kind, c.cid[:], c.cookie[:], r[:], c.request[:], []byte{c.flags}), c.hub)
}
func (c *client) roster(now time.Time, b []byte) error {
	if len(b) < 21 || id(b[5:]) != c.request {
		return nil
	}
	switch b[4] {
	case challenge:
		if len(b) == 37 {
			c.cookie = id(b[21:])
			c.lastCookie = now
			c.requestRoom(now, register)
		}
	case refused:
		if c.slot == 0 {
			switch string(b[21:]) {
			case "room unavailable, check the code and server", "server at capacity", "session already active", "room full or already hosted", "address already active":
				return errors.New(string(b[21:]))
			}
			return errors.New("server rejected this room")
		}
	case welcome:
		if len(b) < 22 || (len(b)-22)%23 != 0 || b[21] == 0 || b[21] > players {
			return nil
		}
		var peers [players + 1]*peer
		for row := b[22:]; len(row) > 0; row = row[23:] {
			i, key := row[0], id(row[1:])
			if i == 0 || i > players || i == b[21] || peers[i] != nil || key == c.cid {
				return nil
			}
			a := netip.AddrPortFrom(netip.AddrFrom4([4]byte(row[17:])), be.Uint16(row[21:]))
			if a.Port() == 0 || c.flags&relayFlag != 0 || (!a.Addr().IsGlobalUnicast() && !(a.Addr().IsLoopback() && c.hub.Addr().IsLoopback())) {
				a = netip.AddrPort{}
			}
			p := c.peers[i]
			if p == nil || p.to != key {
				if c.links == nil {
					c.links = make(map[id]*link)
				}
				if c.links[key] == nil {
					if len(c.links) >= 256 {
						return errors.New("too many peer changes, create a new room")
					}
					c.links[key] = newLink(c.key, c.cid, key)
				}
				p = &peer{link: c.links[key]}
				for j := range p.probes {
					p.probes[j] = map[uint64]time.Time{}
				}
			}
			if p.addr != a {
				p.direct = false
				p.last[1] = time.Time{}
				p.addr = a
			}
			peers[i] = p
		}
		c.slot = b[21]
		c.peers = peers
		c.lastHub = now
	}
	return nil
}
func (c *client) check(p *peer, i int) {
	a, b := c.checks[i], p.checks[i]
	if a.tick == 0 || a.tick != b.tick {
		return
	}
	if a.digest != b.digest {
		if !c.mismatch {
			fmt.Printf("[room] desync at tick %d\n", a.tick)
		}
		c.mismatch = true
	} else {
		c.state.Checks++
		fmt.Printf("[room] simulation matched at tick %d\n", a.tick)
	}
	p.checks[i] = sample{}
}
func decodeSample(body []byte) (sample, int) {
	s := sample{binary.LittleEndian.Uint32(body), binary.LittleEndian.Uint64(body[4:])}
	return s, int(s.tick / 90 % 16)
}
func (c *client) inbound(now time.Time, b []byte, src netip.AddrPort) error {
	if len(b) < 5 || len(b) > maxPacket || string(b[:4]) != version {
		return nil
	}
	if src == c.hub && b[4] != packet {
		return c.roster(now, b)
	}
	if len(b) < header || b[4] != packet {
		return nil
	}
	for i, p := range c.peers {
		if p == nil || p.to != id(b[5:]) {
			continue
		}
		route := 0
		if src != c.hub {
			if !p.addr.IsValid() || src != p.addr {
				return nil
			}
			route = 1
		}
		data := p.open(b)
		if len(data) == 0 {
			return nil
		}
		body := data[1:]
		switch data[0] {
		case ping:
			if len(body) == 8 {
				c.send(p.seal(pong, body), src)
			}
		case pong:
			if len(body) != 8 {
				return nil
			}
			n := be.Uint64(body)
			if start, ok := p.probes[route][n]; ok && now.Sub(start) < failover {
				delete(p.probes[route], n)
				p.last[route] = now
				p.rtt[route] = now.Sub(start)
				if route == 1 {
					p.direct = true
				}
			}
		case game:
			if c.local.IsValid() && len(body) > 0 && len(body) <= maxGame {
				c.deliver(append(append(c.localID[:16:16], dataLocal, byte(i)), body...), c.local)
			}
		case checksum:
			if len(body) == 12 {
				s, j := decodeSample(body)
				p.checks[j] = s
				c.check(p, j)
			}
		}
		return nil
	}
	return nil
}
func (c *client) fromGame(now time.Time, b []byte, src netip.AddrPort) {
	if len(b) < 18 || len(b) > 18+maxGame || !src.Addr().IsLoopback() || id(b) != c.localID {
		return
	}
	if b[16] == bindLocal && len(b) == 18 {
		c.local = src
		return
	}
	if src != c.local {
		return
	}
	body := b[18:]
	kind := game
	switch b[16] {
	case closeLocal:
		c.local = netip.AddrPort{}
		return
	case dataLocal:
		if len(body) == 0 {
			return
		}
	case hashLocal:
		if len(body) != 12 {
			return
		}
		kind = checksum
		s, j := decodeSample(body)
		if s.tick <= c.lastTick {
			c.checks = [16]sample{}
			c.mismatch = false
			c.state.Checks = 0
			for _, p := range c.peers {
				if p != nil {
					p.checks = [16]sample{}
				}
			}
		}
		c.lastTick = s.tick
		c.checks[j] = s
		for _, p := range c.peers {
			if p != nil {
				c.check(p, j)
			}
		}
	default:
		return
	}
	for i, p := range c.peers {
		if p == nil || (b[17] != 0 && b[17] != byte(i)) {
			continue
		}
		payload := p.seal(kind, body)
		if p.direct {
			c.send(payload, p.addr)
			// Keep a bounded tail for a path change. Duplicate game messages
			// are discarded by the common authenticated receive window.
			if len(p.backup) >= 128 {
				p.backup = p.backup[1:]
			}
			p.backup = append(p.backup, saved{now, payload})
		} else {
			c.send(payload, c.hub)
		}
	}
}
func (c *client) update(now time.Time) status {
	if now.Sub(c.lastRequest) >= time.Second {
		c.requestRoom(now, register)
	}
	st := status{Slot: int(c.slot), Checks: c.state.Checks}
	for _, p := range c.peers {
		if p == nil {
			continue
		}
		st.Peers++
		for r, a := range []netip.AddrPort{c.hub, p.addr} {
			if !a.IsValid() {
				continue
			}
			for n, t := range p.probes[r] {
				if now.Sub(t) >= failover {
					delete(p.probes[r], n)
				}
			}
			n := p.seq + 1
			p.probes[r][n] = now
			c.send(p.seal(ping, be.AppendUint64(nil, n)), a)
		}
		for len(p.backup) > 0 && now.Sub(p.backup[0].when) > failover+period {
			p.backup = p.backup[1:]
		}
		if p.direct && now.Sub(p.last[1]) > failover {
			p.direct = false
			for _, s := range p.backup {
				c.send(s.data, c.hub)
			}
			p.backup = nil
		}
		r := 0
		if p.direct {
			r = 1
			st.Direct++
		} else if now.Sub(p.last[0]) < 3*time.Second {
			st.Relayed++
		}
		if delay := int(p.rtt[r].Milliseconds()); delay > st.Ping {
			st.Ping = delay
		}
	}
	if st.Peers > st.Direct+st.Relayed {
		st.Warning = "Waiting for a peer"
	}
	if c.slot != 0 && now.Sub(c.lastHub) > 5*time.Second {
		st.Warning = "Reconnecting to server"
	}
	if c.mismatch {
		st.Warning = "Game states differ. Restart this match."
	}
	if st.Direct != c.state.Direct || st.Relayed != c.state.Relayed || st.Warning != c.state.Warning {
		fmt.Printf("[room] direct=%d relay=%d ping=%dms %s\n", st.Direct, st.Relayed, st.Ping, st.Warning)
	}
	c.state = st
	if c.local.IsValid() {
		warning := byte(0)
		if st.Warning != "" {
			warning = 1
		}
		if c.mismatch {
			warning = 2
		}
		c.deliver(append(c.localID[:16:16], statusLocal, byte(st.Peers), byte(st.Direct), byte(st.Relayed), byte(st.Ping>>8), byte(st.Ping), warning), c.local)
	}
	return st
}

type datagram struct {
	local bool
	from  netip.AddrPort
	b     []byte
}

func readLoop(ctx context.Context, conn socket, local bool, in chan<- datagram) {
	var buf [maxPacket + 1]byte
	for {
		n, from, e := conn.ReadFromUDPAddrPort(buf[:])
		if e != nil {
			if errors.Is(e, net.ErrClosed) {
				return
			}
			// Windows can report ICMP port unreachable after a failed direct probe.
			time.Sleep(5 * time.Millisecond)
			continue
		}
		d := datagram{local, from, append([]byte(nil), buf[:n]...)}
		select {
		case in <- d:
		case <-ctx.Done():
			return
		}
	}
}
func connect(ctx context.Context, server string, key id, flags byte, ready func(string), publish func(status)) error {
	a, e := net.ResolveUDPAddr("udp4", server)
	if e != nil || a.IP.To4() == nil || a.Port == 0 || a.IP.IsUnspecified() || a.IP.IsMulticast() {
		return errors.New("enter an IPv4 server or hostname with its UDP port")
	}
	netConn, e := listen(nil)
	if e != nil {
		return e
	}
	defer netConn.Close()
	local, e := listen(&net.UDPAddr{IP: net.IPv4(127, 0, 0, 1)})
	if e != nil {
		return e
	}
	defer local.Close()
	ctx, cancel := context.WithCancel(ctx)
	defer cancel()
	in := make(chan datagram, 256)
	go readLoop(ctx, netConn, false, in)
	go readLoop(ctx, local, true, in)
	c := client{key: key, cid: randomID(), localID: randomID(), hub: netip.AddrPortFrom(a.AddrPort().Addr().Unmap(), uint16(a.Port)), flags: flags,
		send:    func(b []byte, to netip.AddrPort) { netConn.WriteToUDPAddrPort(b, to) },
		deliver: func(b []byte, to netip.AddrPort) { local.WriteToUDPAddrPort(b, to) }}
	start := time.Now()
	c.requestRoom(start, register)
	tick := time.NewTicker(period)
	defer tick.Stop()
	defer func() {
		if c.slot != 0 {
			c.requestRoom(time.Now(), leave)
		}
	}()
	for {
		select {
		case <-ctx.Done():
			return nil
		case now := <-tick.C:
			if c.slot == 0 && now.Sub(start) > 8*time.Second {
				return errors.New("server timed out, check the address and UDP port")
			}
			if c.slot != 0 || now.Sub(c.lastRequest) >= time.Second {
				st := c.update(now)
				if c.slot != 0 {
					publish(st)
				}
			}
		case d := <-in:
			now := time.Now()
			if d.local {
				c.fromGame(now, d.b, d.from)
				continue
			}
			waiting := c.slot == 0
			if e := c.inbound(now, d.b, d.from); e != nil {
				return e
			}
			if waiting && c.slot != 0 {
				fmt.Printf("[room] registered slot %d\n", c.slot)
				ready(fmt.Sprintf("%d:%x", local.LocalAddr().(*net.UDPAddr).Port, c.localID[:]))
				publish(c.update(now))
			}
		}
	}
}
