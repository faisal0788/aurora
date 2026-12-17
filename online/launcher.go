package main

import (
	"context"
	_ "embed"
	"encoding/json"
	"errors"
	"fmt"
	"net"
	"net/http"
	"os"
	"os/exec"
	"runtime"
	"sync"
	"time"
)

//go:embed room.html
var page []byte

type view struct {
	status
	options
	Phase, Error string
}
type panel struct {
	sync.Mutex
	view
	endpoint   string
	cancel     context.CancelFunc
	generation uint64
	seen       time.Time
}

func (p *panel) leave() {
	if p.cancel != nil {
		p.cancel()
		p.cancel = nil
	}
	p.generation++
	p.endpoint = ""
	p.view = view{Phase: "idle", options: options{Server: p.Server, Relay: p.options.Relay, Host: true}}
}

func (p *panel) handle(ctx context.Context, args []string, action string, o options) error {
	switch action {
	case "/status":
		return nil
	case "/connect":
		if p.Phase != "idle" {
			return errors.New("leave this room first")
		}
		if o.Host {
			o.Code = ""
		}
		address, key, flags, e := o.resolve()
		if e != nil {
			return e
		}
		p.leave()
		p.Phase = "connecting"
		p.options = o
		p.Server = address
		p.Code = ""
		session, cancel := context.WithCancel(ctx)
		p.cancel = cancel
		generation := p.generation
		go func() {
			e := connect(session, address, key, flags, func(local string) {
				p.Lock()
				defer p.Unlock()
				if p.generation != generation {
					return
				}
				p.endpoint = local
				p.Phase = "ready"
				p.Code = key.String()
			}, func(s status) {
				p.Lock()
				defer p.Unlock()
				if p.generation == generation {
					p.status = s
				}
			})
			if e != nil {
				p.Lock()
				defer p.Unlock()
				if p.generation == generation {
					if p.Phase != "playing" {
						p.leave()
					}
					p.Error = e.Error()
				}
			}
		}()
	case "/launch":
		if p.Phase != "ready" {
			return errors.New("connect to a room first")
		}
		cmd, e := gameCommand(args, p.endpoint)
		if e != nil {
			return e
		}
		if e = cmd.Start(); e != nil {
			return e
		}
		p.Phase = "playing"
		go func() {
			e := cmd.Wait()
			p.Lock()
			defer p.Unlock()
			p.leave()
			if e != nil {
				p.Error = "The game closed unexpectedly. Check the game log."
			}
		}()
	case "/leave":
		if p.Phase == "playing" {
			return errors.New("exit Aurora before leaving the room")
		}
		p.leave()
	default:
		return errors.New("unknown action")
	}
	return nil
}

func (p *panel) handler(ctx context.Context, addr, token string, args []string) http.Handler {
	return http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Cache-Control", "no-store")
		w.Header().Set("Referrer-Policy", "no-referrer")
		w.Header().Set("Content-Security-Policy", "default-src 'none'; connect-src 'self'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'")
		if r.Host != addr {
			http.NotFound(w, r)
			return
		}
		if r.Method == "GET" && r.URL.Path == "/" {
			w.Header().Set("Content-Type", "text/html; charset=utf-8")
			w.Write(page)
			return
		}
		if r.Method != "POST" || r.Header.Get("Origin") != "http://"+addr || r.Header.Get("X-Aurora") != token {
			http.Error(w, "unauthorized", http.StatusForbidden)
			return
		}
		var o options
		if r.URL.Path == "/connect" {
			if e := json.NewDecoder(http.MaxBytesReader(w, r.Body, 1024)).Decode(&o); e != nil {
				http.Error(w, "invalid request", 400)
				return
			}
		}
		p.Lock()
		p.seen = time.Now()
		e := p.handle(ctx, args, r.URL.Path, o)
		v := p.view
		p.Unlock()
		if e != nil {
			http.Error(w, e.Error(), 400)
			return
		}
		w.Header().Set("Content-Type", "application/json")
		json.NewEncoder(w).Encode(v)
	})
}

func launcher(ctx context.Context, server string, relay bool, args []string) error {
	listener, e := net.Listen("tcp4", "127.0.0.1:0")
	if e != nil {
		return e
	}
	addr := listener.Addr().String()
	p := &panel{seen: time.Now(), view: view{Phase: "idle", options: options{Server: server, Host: true, Relay: relay}}}
	token := randomID().String()
	url := "http://" + addr + "/#" + token
	ctx, cancel := context.WithCancel(ctx)
	defer cancel()
	srv := &http.Server{Handler: p.handler(ctx, addr, token, args), ReadTimeout: 4 * time.Second, WriteTimeout: 4 * time.Second, IdleTimeout: 10 * time.Second, MaxHeaderBytes: 4096}
	defer srv.Close()
	done := make(chan error, 1)
	go func() { done <- srv.Serve(listener) }()
	fmt.Println("Open this private link on this computer to play", url)
	if os.Getenv("AURORA_NO_BROWSER") == "" {
		cmd := exec.Command("xdg-open", url)
		if runtime.GOOS == "windows" {
			cmd = exec.Command("rundll32.exe", "url.dll,FileProtocolHandler", url)
		}
		// Do not pass the AppImage Python or library search paths to a system browser.
		if os.Getenv("AURORA_APPDIR") != "" {
			cmd.Env = append(os.Environ(), "LD_LIBRARY_PATH=", "PYTHONHOME=")
		}
		go cmd.Run()
	}
	ticker := time.NewTicker(5 * time.Second)
	defer ticker.Stop()
	for {
		select {
		case e := <-done:
			return e
		case <-ctx.Done():
			return nil
		case <-ticker.C:
			p.Lock()
			idle := p.Phase != "playing" && time.Since(p.seen) > 90*time.Second
			p.Unlock()
			if idle {
				return nil
			}
		}
	}
}
