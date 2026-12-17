// Preview 13 private rooms. Only a room fingerprint goes to the rendezvous
// service. An invitation is a random bearer key shared out of band.
package main

import (
	"crypto/aes"
	"crypto/cipher"
	"crypto/hmac"
	"crypto/rand"
	"crypto/sha256"
	"encoding/base32"
	"encoding/binary"
	"errors"
	"strings"
)

const (
	version      = "AU13"
	hello   byte = iota
	challenge
	register
	welcome
	refused
	leave
	packet
)
const (
	ping byte = iota
	pong
	game
	checksum
)
const (
	players   = 8
	maxGame   = 1470
	maxPacket = maxGame + 80
	idSize    = 16
	header    = 5 + 2*idSize + 8
)

type id [idSize]byte

var be = binary.BigEndian
var encoding = base32.StdEncoding.WithPadding(base32.NoPadding)

func randomID() (v id) {
	if _, e := rand.Read(v[:]); e != nil {
		panic(e)
	}
	return
}
func (v id) String() string { return encoding.EncodeToString(v[:]) }
func invite(s string) (id, error) {
	s = strings.ToUpper(strings.TrimSpace(s))
	b, e := encoding.DecodeString(s)
	if e != nil || len(b) != idSize || encoding.EncodeToString(b) != s {
		return id{}, errors.New("enter the 26 characters of the invite code")
	}
	return id(b), nil
}
func mac(key id, parts ...[]byte) []byte {
	h := hmac.New(sha256.New, key[:])
	for _, p := range parts {
		h.Write(p)
	}
	return h.Sum(nil)
}
func roomID(key id) id { return id(mac(key, []byte(version+"-room"))) }
func msg(kind byte, parts ...[]byte) []byte {
	b := append([]byte(version), kind)
	for _, p := range parts {
		b = append(b, p...)
	}
	return b
}

// Each direction and each connection has a separate key. Counters never
// restart under that key. A single receive window covers both paths.
type link struct {
	send, recv cipher.AEAD
	from, to   id
	seq, high  uint64
	seen       [256]uint64
}

func newLink(key, from, to id) *link {
	aead := func(a, b id) cipher.AEAD {
		block, e := aes.NewCipher(mac(key, []byte(version+"-game"), a[:], b[:]))
		if e != nil {
			panic(e)
		}
		g, e := cipher.NewGCM(block)
		if e != nil {
			panic(e)
		}
		return g
	}
	return &link{send: aead(from, to), recv: aead(to, from), from: from, to: to}
}
func (l *link) seal(kind byte, body []byte) []byte {
	l.seq++
	if l.seq == 0 {
		panic("packet counter exhausted")
	}
	h := msg(packet, l.from[:], l.to[:], be.AppendUint64(nil, l.seq))
	return l.send.Seal(h, h[len(h)-12:], append([]byte{kind}, body...), h)
}
func (l *link) open(b []byte) []byte {
	if len(b) < header+17 || string(b[:4]) != version || b[4] != packet || id(b[5:]) != l.to || id(b[21:]) != l.from {
		return nil
	}
	n := be.Uint64(b[header-8:])
	if n == 0 || (n <= l.high && l.high-n >= 256) || l.seen[n%256] == n {
		return nil
	}
	out, e := l.recv.Open(nil, b[header-12:header], b[header:], b[:header])
	if e != nil {
		return nil
	}
	if n > l.high {
		l.high = n
	}
	l.seen[n%256] = n
	return out
}
