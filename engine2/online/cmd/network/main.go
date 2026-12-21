// Internal transport for the SDL game. No listener, credentials in arguments,
// custom URLs from a player, or external launcher. stdin closes with the game.
package main

import (
	"bufio"
	"context"
	"crypto/rand"
	"encoding/base32"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"os"
	"strings"
	"time"

	"github.com/coder/websocket"
	"github.com/faisal0788/aurora/engine2/online/internal/wire"
)

// A self-hosted build can supply its own deployment at link time.
var endpoint = wire.Endpoint
var client = &http.Client{CheckRedirect: func(*http.Request, []*http.Request) error { return errors.New("unexpected redirect") }}

func list() error {
	url := strings.TrimSuffix(strings.Replace(strings.Replace(endpoint, "wss://", "https://", 1), "ws://", "http://", 1), "/connect") + "/status"
	ctx, cancel := context.WithTimeout(context.Background(), 5*time.Second)
	defer cancel()
	req, err := http.NewRequestWithContext(ctx, "GET", url, nil)
	if err != nil {
		return err
	}
	start := time.Now()
	res, err := client.Do(req)
	if err != nil {
		return err
	}
	defer res.Body.Close()
	if res.StatusCode != 200 {
		return errors.New("offline")
	}
	var data struct {
		Online   bool
		Protocol int
		Rooms    []struct {
			ID                string
			Capacity, Players int
			Playing           bool
		}
	}
	if err = json.NewDecoder(io.LimitReader(res.Body, 8192)).Decode(&data); err != nil || !data.Online || data.Protocol != 11 || len(data.Rooms) != 3 {
		return errors.New("no directory")
	}
	var msg strings.Builder
	fmt.Fprintf(&msg, "ROOMS %d", time.Since(start).Milliseconds())
	for i, r := range data.Rooms {
		if r.ID != [3]string{"open", "bay", "basin"}[i] || r.Capacity != [3]int{2, 2, 4}[i] || r.Players < 0 || r.Players > r.Capacity {
			return errors.New("bad directory")
		}
		busy := 0
		if r.Playing {
			busy = 1
		}
		fmt.Fprintf(&msg, " %d %d", r.Players, busy)
	}
	fmt.Println(msg.String())
	return nil
}
func invite() string {
	var data [7]byte
	rand.Read(data[:])
	return base32.StdEncoding.EncodeToString(data[:])[:10]
}
func reject(reason string) { fmt.Println("X " + reason) }
func main() {
	in := bufio.NewScanner(os.Stdin)
	in.Buffer(make([]byte, 256), 256)
	if !in.Scan() {
		return
	}
	room := in.Text()
	if room == "list" {
		if list() != nil {
			fmt.Println("OFFLINE")
		}
		return
	}
	create := room == "new"
	if create {
		room = invite()
	}
	if !wire.ValidRoom(room) || !in.Scan() || !wire.ValidHello(room, in.Text()) {
		reject("Incompatible match type.")
		return
	}
	first := append([]byte(nil), in.Bytes()...)
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	dial, done := context.WithTimeout(ctx, 6*time.Second)
	headers := http.Header{wire.RoomHeader: {room}}
	if create {
		headers.Set(wire.CreateHeader, "1")
	}
	ws, res, err := websocket.Dial(dial, endpoint, &websocket.DialOptions{Subprotocols: []string{wire.Protocol}, HTTPHeader: headers, HTTPClient: client})
	done()
	if err != nil {
		if res != nil && res.StatusCode == 429 {
			reject("Too many joins. Wait a minute.")
		} else {
			reject("Online service unavailable. Try again.")
		}
		return
	}
	defer ws.CloseNow()
	if ws.Subprotocol() != wire.Protocol {
		reject("Incompatible internet service.")
		return
	}
	ws.SetReadLimit(32768)
	if wire.Write(ctx, ws, first) != nil {
		return
	}
	if create {
		fmt.Println("I " + room)
	}
	go func() {
		defer cancel()
		for in.Scan() {
			if !wire.ValidOrder(in.Text()) || wire.Write(ctx, ws, in.Bytes()) != nil {
				return
			}
		}
	}()
	for {
		data, err := wire.Read(ctx, ws, 14*time.Second)
		if err != nil {
			return
		}
		if _, err = os.Stdout.Write(data); err != nil {
			return
		}
	}
}
