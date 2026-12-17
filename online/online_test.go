package main

import (
	"bytes"
	"context"
	"encoding/binary"
	"net/http"
	"net/http/httptest"
	"net/netip"
	"testing"
	"time"
)

func TestInvitationAndAuthentication(t *testing.T) {
	k, x, y := randomID(), randomID(), randomID()
	if got, e := invite(k.String()); e != nil || got != k {
		t.Fatal("invite round trip")
	}
	if _, e := invite(k.String()[:25]); e == nil {
		t.Fatal("short code accepted")
	}
	a, b := newLink(k, x, y), newLink(k, y, x)
	one, two := a.seal(game, []byte("first")), a.seal(game, []byte("second"))
	corrupt := bytes.Clone(two)
	corrupt[len(corrupt)-1] ^= 1
	if b.open(corrupt) != nil || a.open(two) != nil || newLink(x, y, x).open(two) != nil {
		t.Fatal("bad tag, reflection or wrong key accepted")
	}
	if string(b.open(two)[1:]) != "second" || string(b.open(one)[1:]) != "first" || b.open(two) != nil {
		t.Fatal("reorder/replay")
	}
	old := a.seal(game, nil)
	for i := 0; i < 256; i++ {
		b.open(a.seal(ping, nil))
	}
	if b.open(old) != nil {
		t.Fatal("expired packet accepted")
	}
}

func endpoint(port uint16) netip.AddrPort {
	return netip.AddrPortFrom(netip.MustParseAddr("127.0.0.1"), port)
}
func TestRoomBoundaries(t *testing.T) {
	now := time.Now()
	var replies [][]byte
	var dest netip.AddrPort
	s := newServer(2, func(b []byte, to netip.AddrPort) { replies = append(replies, b); dest = to })
	k := randomID()
	add := func(port uint16, key id, flags byte, expected byte) id {
		t.Helper()
		from, cid, req := endpoint(port), randomID(), randomID()
		rid := roomID(key)
		s.handle(now, from, msg(hello, cid[:], req[:]))
		challengeReply := replies[len(replies)-1]
		if challengeReply[4] != challenge || len(challengeReply) != 37 {
			t.Fatal("bad cookie")
		}
		registerMsg := msg(register, cid[:], challengeReply[21:], rid[:], req[:], []byte{flags})
		replies = nil
		s.handle(now, endpoint(port+200), registerMsg)
		if len(replies) != 0 {
			t.Fatal("wrong address accepted")
		}
		s.handle(now, from, registerMsg)
		if len(replies) != 1 || replies[0][4] != expected {
			t.Fatal("registration", port)
		}
		return cid
	}
	add(400, k, 0, refused)
	a := add(401, k, hostFlag, welcome)
	b := add(402, k, relayFlag, welcome)
	if !bytes.Equal(replies[0][39:], make([]byte, 6)) {
		t.Fatal("relay leaked address")
	}
	for i := 403; i <= 408; i++ {
		add(uint16(i), k, 0, welcome)
	}
	add(409, k, 0, refused)
	other := add(410, randomID(), hostFlag, welcome)
	add(411, randomID(), hostFlag, refused)
	replies = nil
	s.handle(now, endpoint(401), newLink(k, a, other).seal(game, nil))
	s.handle(now, endpoint(410), newLink(k, a, b).seal(game, nil))
	if len(replies) != 0 {
		t.Fatal("cross-room or spoofed relay")
	}
	s.handle(now, endpoint(401), newLink(k, a, b).seal(game, nil))
	if len(replies) != 1 || dest != endpoint(402) {
		t.Fatal("missing relay")
	}
	s.sweep(now.Add(lease + time.Second))
	if len(s.rooms) != 0 || len(s.byAddr) != 0 {
		t.Fatal("expired rooms")
	}
}

// Exercise both paths and packet loss without relying on NAT/firewall changes.
func TestMidGameFailoverAndRecovery(t *testing.T) {
	now := time.Now()
	a, b, key := randomID(), randomID(), randomID()
	var network [][]byte
	var hosts []netip.AddrPort
	hub, peerAddr, local := endpoint(1000), endpoint(1001), endpoint(1002)
	c := client{key: key, cid: a, localID: randomID(), hub: hub, local: local, slot: 1, lastHub: now, lastRequest: now,
		send:    func(data []byte, to netip.AddrPort) { network = append(network, data); hosts = append(hosts, to) },
		deliver: func([]byte, netip.AddrPort) {}}
	row := msg(welcome, c.request[:], []byte{1, 2}, b[:], []byte{127, 0, 0, 1, 3, 233})
	if err := c.roster(now, row); err != nil {
		t.Fatal(err)
	}
	remote := newLink(key, b, a)
	answer := func() {
		t.Helper()
		for i, data := range network {
			if hosts[i] != peerAddr {
				continue
			}
			opened := remote.open(data)
			if len(opened) > 0 && opened[0] == ping {
				c.inbound(now.Add(20*time.Millisecond), remote.seal(pong, opened[1:]), peerAddr)
			}
		}
	}
	c.update(now)
	answer()
	if !c.peers[2].direct {
		t.Fatal("no direct probe acknowledgement")
	}
	send := func(payload string) {
		c.fromGame(now, append(append(c.localID[:16:16], dataLocal, 2), payload...), local)
	}
	network = nil
	hosts = nil
	send("received")
	send("lost")
	if hosts[0] != peerAddr || string(remote.open(network[0])[1:]) != "received" {
		t.Fatal("direct delivery")
	}
	now = now.Add(failover + 50*time.Millisecond)
	network = nil
	hosts = nil
	c.update(now)
	if c.peers[2].direct {
		t.Fatal("did not fall back")
	}
	got := 0
	for i, data := range network {
		if hosts[i] != hub || data[4] != packet {
			continue
		}
		body := remote.open(data)
		if len(body) > 0 && body[0] == game {
			if string(body[1:]) != "lost" {
				t.Fatal("duplicate message")
			}
			got++
		}
	}
	if got != 1 {
		t.Fatal("lost packet was not recovered")
	}
	answer()
	if !c.peers[2].direct {
		t.Fatal("direct path did not recover")
	}
	// A transient omission from the roster must not reuse AEAD nonces.
	seq := c.peers[2].seq
	c.roster(now, row[:22])
	c.roster(now, row)
	if c.peers[2].seq != seq {
		t.Fatal("counter reset")
	}
}

func TestDesync(t *testing.T) {
	now := time.Now()
	a, b, k := randomID(), randomID(), randomID()
	c := client{local: endpoint(5), hub: endpoint(6), localID: randomID(), send: func([]byte, netip.AddrPort) {}}
	c.peers[2] = &peer{link: newLink(k, a, b)}
	other := newLink(k, b, a)
	sample := func(n uint32, d uint64) []byte {
		return binary.LittleEndian.AppendUint64(binary.LittleEndian.AppendUint32(nil, n), d)
	}
	c.fromGame(now, append(append(c.localID[:16:16], hashLocal, 0), sample(90, 7)...), c.local)
	c.inbound(now, other.seal(checksum, sample(180, 9)), c.hub)
	if c.mismatch {
		t.Fatal("compared different ticks")
	}
	c.inbound(now, other.seal(checksum, sample(90, 7)), c.hub)
	if c.mismatch || c.state.Checks != 1 {
		t.Fatal("missed match")
	}
	c.fromGame(now, append(append(c.localID[:16:16], hashLocal, 0), sample(180, 8)...), c.local)
	if !c.mismatch {
		t.Fatal("missed mismatch")
	}
}

func TestLauncherBoundary(t *testing.T) {
	p := &panel{view: view{Phase: "idle"}}
	handler := p.handler(context.Background(), "127.0.0.1:1234", "token", nil)
	for _, r := range []struct {
		origin, token string
		status        int
	}{
		{"http://127.0.0.1:1234", "", 403}, {"http://example.org", "token", 403}, {"http://127.0.0.1:1234", "token", 200},
	} {
		req := httptest.NewRequest(http.MethodPost, "http://127.0.0.1:1234/status", nil)
		req.Header.Set("Origin", r.origin)
		req.Header.Set("X-Aurora", r.token)
		w := httptest.NewRecorder()
		handler.ServeHTTP(w, req)
		if w.Code != r.status {
			t.Fatal("invalid launcher access")
		}
	}
}
