// Package wire describes the small, versioned WebSocket envelope around
// Tideline's line protocol. A client message always contains one command.
// Replies can contain fragments or several lines of the same match stream.
package wire

import (
	"context"
	"errors"
	"github.com/coder/websocket"
	"net"
	"regexp"
	"time"
)

const (
	Path         = "/tideline"
	Protocol     = "tideline.v11"
	CreateHeader = "X-Tideline-Create"
	RoomHeader   = "X-Tideline-Room"
	Endpoint     = "wss://games.arc.net.pk/tideline/connect"
)

var (
	invitation = regexp.MustCompile("^[A-Z2-7]{10}$")
	rejoin     = regexp.MustCompile("^(RESUME11 [a-f0-9]{32}|TIDELINE-11 [a-f0-9]{32} [0-9]{1,9} [0-9]{1,9} [0-9]{1,20})$")
	order      = regexp.MustCompile("^[0-9]{1,3} [0-9]{1,7} [0-9]{1,4} [0-9]{1,7}$")
)

func Private(room string) bool { return invitation.MatchString(room) }
func ValidRoom(room string) bool {
	return room == "quick" || room == "open" || room == "bay" || room == "basin" || Private(room)
}
func ValidHello(room, line string) bool {
	if rejoin.MatchString(line) {
		return true
	}
	if room == "quick" {
		return line == "TIDELINE-11 QUICK"
	}
	return line == "TIDELINE-11"
}
func ValidOrder(line string) bool {
	return line == "H" || line == "V 1" || line == "V 0" || order.MatchString(line)
}

func Read(ctx context.Context, ws *websocket.Conn, timeout time.Duration) ([]byte, error) {
	ctx, cancel := context.WithTimeout(ctx, timeout)
	defer cancel()
	kind, b, err := ws.Read(ctx)
	if err == nil && (kind != websocket.MessageBinary || len(b) == 0) {
		err = errors.New("expected binary packet")
	}
	return b, err
}
func Write(ctx context.Context, ws *websocket.Conn, b []byte) error {
	ctx, cancel := context.WithTimeout(ctx, 4*time.Second)
	defer cancel()
	return ws.Write(ctx, websocket.MessageBinary, b)
}
func WriteTCP(c net.Conn, b []byte) error {
	if err := c.SetWriteDeadline(time.Now().Add(4 * time.Second)); err != nil {
		return err
	}
	_, err := c.Write(b)
	return err
}
