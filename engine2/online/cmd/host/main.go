// Tideline's internet entry point. Keep this behind an HTTPS reverse proxy.
// The public entry point speaks only versioned Tideline game messages.
package main

import (
	"bytes"
	"context"
	_ "embed"
	"encoding/json"
	"flag"
	"html/template"
	"io"
	"log"
	"net"
	"net/http"
	"os"
	"os/signal"
	"path/filepath"
	"strings"
	"sync"
	"syscall"
	"time"

	"github.com/coder/websocket"
	"github.com/faisal0788/aurora/engine2/online/internal/wire"
)

//go:embed index.html
var page []byte

var home = template.Must(template.New("site").Parse(string(page)))
var packages = []string{"Tideline-Linux-x86_64.run", "Tideline-x86_64.AppImage", "Tideline-Windows-x64-Setup.exe", "Tideline-macOS-Universal.dmg", "SHA256SUMS.txt"}
var transfers = make(chan struct{}, 5)

func downloadsReady() bool {
	for _, name := range packages {
		st, e := os.Lstat(filepath.Join("downloads", name))
		if e != nil || !st.Mode().IsRegular() || st.Size() == 0 {
			return false
		}
	}
	return true
}

type limiter struct {
	mu     sync.Mutex
	slots  map[string]int
	window time.Time
}

func (l *limiter) allow(req *http.Request) bool {
	ip := net.ParseIP(req.Header.Get("CF-Connecting-IP"))
	if ip == nil {
		host, _, _ := net.SplitHostPort(req.RemoteAddr)
		ip = net.ParseIP(host)
	}
	l.mu.Lock()
	defer l.mu.Unlock()
	if time.Since(l.window) > time.Minute {
		l.slots = make(map[string]int)
		l.window = time.Now()
	}
	if len(l.slots) >= 2048 {
		return false
	}
	l.slots[ip.String()]++
	return l.slots[ip.String()] <= 32
}

type gateway struct {
	pool  *pool
	limit limiter
	slots chan struct{}
}

func (g *gateway) ServeHTTP(w http.ResponseWriter, r *http.Request) {
	w.Header().Set("Cache-Control", "no-store")
	w.Header().Set("X-Content-Type-Options", "nosniff")
	w.Header().Set("Content-Security-Policy", "default-src 'none'; img-src 'self'; style-src 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'")
	w.Header().Set("Referrer-Policy", "no-referrer")
	if r.Method != "GET" && r.Method != "HEAD" {
		w.Header().Set("Allow", "GET, HEAD")
		w.WriteHeader(405)
		return
	}
	switch r.URL.Path {
	case wire.Path + "/coast.webp":
		http.ServeFile(w, r, "coast.webp")
	case wire.Path, wire.Path + "/", wire.Path + "/status":
		type public struct {
			ID       string `json:"id"`
			Name     string `json:"name"`
			Capacity int    `json:"capacity"`
			Players  int    `json:"players"`
			Playing  bool   `json:"playing"`
		}
		rooms := []public{{"open", "Glasswater Bay", 2, 0, false}, {"bay", "Breakwater Bay", 2, 0, false}, {"basin", "Crosswind Basin", 4, 0, false}}
		g.pool.mu.Lock()
		g.pool.clean(time.Now(), false)
		ok := g.pool.rooms["quick"] != nil
		for i, info := range rooms {
			if arena := g.pool.rooms[info.ID]; arena != nil {
				rooms[i].Players = arena.users
				rooms[i].Playing = arena.playing.Load()
			}
		}
		g.pool.mu.Unlock()
		if r.URL.Path != wire.Path+"/status" {
			state := "Online"
			if !ok {
				state = "Starting"
			}
			w.Header().Set("Content-Type", "text/html; charset=utf-8")
			home.Execute(w, struct {
				Ready   bool
				Service string
				Rooms   []public
			}{downloadsReady(), state, rooms})
			return
		}
		w.Header().Set("Content-Type", "application/json")
		if !ok {
			w.WriteHeader(503)
		}
		json.NewEncoder(w).Encode(struct {
			Online   bool     `json:"online"`
			Protocol int      `json:"protocol"`
			Rooms    []public `json:"rooms"`
		}{ok, 11, rooms})
	case wire.Path + "/connect":
		g.connect(w, r)
	default:
		for _, name := range packages {
			if r.URL.Path == wire.Path+"/downloads/"+name && downloadsReady() {
				select {
				case transfers <- struct{}{}:
					defer func() { <-transfers }()
				default:
					w.WriteHeader(503)
					return
				}
				w.Header().Set("Content-Disposition", "attachment; filename="+name)
				w.Header().Set("Content-Type", "application/octet-stream")
				http.NewResponseController(w).SetWriteDeadline(time.Now().Add(10 * time.Minute))
				http.ServeFile(w, r, filepath.Join("downloads", name))
				return
			}
		}
		http.NotFound(w, r)
	}
}
func (g *gateway) connect(w http.ResponseWriter, r *http.Request) {
	room := r.Header.Get(wire.RoomHeader)
	if r.Method != "GET" || r.URL.RawQuery != "" || r.Header.Get("Origin") != "" || r.Header.Get("Sec-WebSocket-Protocol") != wire.Protocol || !wire.ValidRoom(room) {
		http.Error(w, "Use a compatible Tideline client.", http.StatusBadRequest)
		return
	}
	if !g.limit.allow(r) {
		http.Error(w, "Retry in one minute.", 429)
		return
	}
	select {
	case g.slots <- struct{}{}:
		defer func() { <-g.slots }()
	default:
		http.Error(w, "Busy", 503)
		return
	}
	ws, err := websocket.Accept(w, r, &websocket.AcceptOptions{Subprotocols: []string{wire.Protocol}})
	if err != nil {
		return
	}
	defer ws.CloseNow()
	ws.SetReadLimit(128)
	ctx, cancel := context.WithCancel(r.Context())
	defer cancel()
	greeting, err := wire.Read(ctx, ws, 5*time.Second)
	if err != nil || !wire.ValidHello(room, string(greeting)) {
		wire.Write(ctx, ws, []byte("X Use Quick match for public play or Join server with a room code.\n"))
		return
	}
	peer, leave, err := g.pool.join(room, r.Header.Get(wire.CreateHeader) == "1")
	if err != nil {
		wire.Write(ctx, ws, []byte("X "+err.Error()+"\n"))
		return
	}
	defer leave()
	if wire.WriteTCP(peer, append(greeting, '\n')) != nil {
		return
	}
	// End either direction when its partner closes. Timers cover hung peers
	// as well as a lost tunnel. The game sends heartbeats every two seconds.
	go func() {
		defer cancel()
		defer peer.Close()
		tokens := 1024.
		prev := time.Now()
		for {
			line, err := wire.Read(ctx, ws, 12*time.Second)
			if err != nil || !wire.ValidOrder(string(line)) {
				return
			}
			now := time.Now()
			tokens = min(1024., tokens+now.Sub(prev).Seconds()*512) - 1
			prev = now
			if tokens < 0 || wire.WriteTCP(peer, append(line, '\n')) != nil {
				return
			}
		}
	}()
	lineStart := true
	buf := make([]byte, 32768)
	for {
		peer.SetReadDeadline(time.Now().Add(12 * time.Second))
		n, err := peer.Read(buf)
		if n > 0 && room != "quick" && !peer.arena.playing.Load() {
			if lineStart && buf[0] == 'M' || bytes.Contains(buf[:n], []byte("\nM")) {
				peer.arena.playing.Store(true)
			}
			lineStart = buf[n-1] == '\n'
		}
		if n > 0 && wire.Write(ctx, ws, buf[:n]) != nil {
			return
		}
		if err != nil {
			return
		}
	}
}
func main() {
	port := flag.String("port", "48910", "loopback HTTP port")
	server := flag.String("server", "./tideline-server", "path to the matching headless game binary")
	flag.Parse()
	if strings.ContainsAny(*port, ":/") {
		log.Fatal("expected a port")
	}
	listener, err := net.Listen("tcp4", net.JoinHostPort("127.0.0.1", *port))
	if err != nil {
		log.Fatal(err)
	}
	p := &pool{rooms: make(map[string]*worker), executable: *server}
	if _, err := p.get("quick"); err != nil {
		log.Fatal(err)
	}
	ctx, cancel := signal.NotifyContext(context.Background(), os.Interrupt, syscall.SIGTERM)
	defer cancel()
	srv := http.Server{Handler: &gateway{pool: p, slots: make(chan struct{}, 24)}, ReadHeaderTimeout: 5 * time.Second, IdleTimeout: 20 * time.Second, WriteTimeout: 10 * time.Second, MaxHeaderBytes: 16384, ErrorLog: log.New(io.Discard, "", 0)}
	log.Printf("Tideline host ready at %s", listener.Addr())
	go func() {
		if err := srv.Serve(listener); err != http.ErrServerClosed {
			log.Println("Listener stopped")
			cancel()
		}
	}()
	p.run(ctx)
	srv.Close()
}
