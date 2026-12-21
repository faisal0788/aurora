package main

import (
	"bufio"
	"context"
	"errors"
	"github.com/faisal0788/aurora/engine2/online/internal/wire"
	"net"
	"os/exec"
	"strconv"
	"sync"
	"sync/atomic"
	"time"
)

// Only the local, fixed server binary can become a match worker. Clients
// cannot supply an executable, port, game flags or host address.
type worker struct {
	playing atomic.Bool
	addr    string
	proc    *exec.Cmd
	done    chan struct{}
	users   int
	idle    time.Time
}
type match struct {
	net.Conn
	arena *worker
}
type pool struct {
	mu         sync.Mutex
	rooms      map[string]*worker
	executable string
}

func (p *pool) start(room string) (*worker, error) {
	// Select an unused loopback port and require the child to confirm that it
	// actually acquired this same address before forwarding any game traffic.
	listener, err := net.Listen("tcp4", "127.0.0.1:0")
	if err != nil {
		return nil, err
	}
	addr := listener.Addr().String()
	port := strconv.Itoa(listener.Addr().(*net.TCPAddr).Port)
	args := []string{"--bind", "127.0.0.1", "--port", port, "--beta", "--weather", "changing", "--cycle", "12"}
	if room == "quick" {
		args = append(args, "--matchmaking")
	} else {
		args = append(args, "--lobby")
	}
	switch room {
	case "bay":
		args = append(args, "--bay", "--expedition")
	case "basin":
		args = append(args, "--players", "4", "--teams", "0,0,1,1")
	}
	cmd := exec.Command(p.executable, args...)
	stream, err := cmd.StdoutPipe()
	listener.Close()
	if err != nil {
		return nil, err
	}
	if err = cmd.Start(); err != nil {
		return nil, err
	}
	w := &worker{addr: addr, proc: cmd, done: make(chan struct{}), idle: time.Now()}
	ready := make(chan bool, 1)
	go func() {
		defer close(w.done)
		s := bufio.NewScanner(stream)
		ready <- s.Scan() && s.Text() == "READY 127.0.0.1 "+port
		for s.Scan() {
		} // Drain the server. Never log seats or incoming commands.
		cmd.Wait()
	}()
	select {
	case ok := <-ready:
		if ok {
			return w, nil
		}
	case <-time.After(4 * time.Second):
	}
	cmd.Process.Kill()
	return nil, errors.New("match worker did not become ready")
}
func (w *worker) expired(room string, now time.Time) bool {
	if room == "quick" || w.users != 0 {
		return false
	}
	// Only started matches issue resumable seats. Free a cancelled invitation
	// immediately so an empty lobby cannot block someone else's game.
	if wire.Private(room) && !w.playing.Load() {
		return true
	}
	return now.Sub(w.idle) > 75*time.Second
}

func (p *pool) clean(now time.Time, stop bool) {
	for name, w := range p.rooms {
		select {
		case <-w.done:
			delete(p.rooms, name)
			continue
		default:
		}
		// Keep a running game available beyond the native 60 second rejoin window.
		if stop || w.expired(name, now) {
			w.proc.Process.Kill()
			<-w.done
			delete(p.rooms, name)
		}
	}
}
func (p *pool) get(room string) (*worker, error) {
	p.clean(time.Now(), false)
	if w := p.rooms[room]; w != nil {
		return w, nil
	}
	if wire.Private(room) {
		count := 0
		for name := range p.rooms {
			if wire.Private(name) {
				count++
			}
		}
		if count >= 2 {
			return nil, errors.New("Both invitation rooms are in use. Try Quick match.")
		}
	}
	w, err := p.start(room)
	if err != nil {
		return nil, errors.New("Game server unavailable. Try again shortly.")
	}
	p.rooms[room] = w
	return w, nil
}
func (p *pool) join(room string, create bool) (*match, func(), error) {
	p.mu.Lock()
	defer p.mu.Unlock()
	p.clean(time.Now(), false)
	if wire.Private(room) {
		if create && p.rooms[room] != nil {
			return nil, nil, errors.New("Room already exists. Create a new one.")
		}
		if !create && p.rooms[room] == nil {
			return nil, nil, errors.New("Room not found. Check the invitation code.")
		}
	}
	w, err := p.get(room)
	if err != nil {
		return nil, nil, err
	}
	limit := 2
	if room == "basin" {
		limit = 4
	}
	if room == "quick" {
		limit = 12
	}
	if w.users >= limit {
		return nil, nil, errors.New("Room full. Try again shortly.")
	}
	c, err := net.DialTimeout("tcp4", w.addr, time.Second)
	if err != nil {
		return nil, nil, errors.New("Match restarting. Try again.")
	}
	w.users++
	return &match{c, w}, func() { c.Close(); p.mu.Lock(); defer p.mu.Unlock(); w.users--; w.idle = time.Now() }, nil
}
func (p *pool) run(ctx context.Context) {
	t := time.NewTicker(5 * time.Second)
	defer t.Stop()
	for {
		select {
		case <-ctx.Done():
			p.mu.Lock()
			p.clean(time.Time{}, true)
			p.mu.Unlock()
			return
		case <-t.C:
			p.mu.Lock()
			p.get("quick")
			p.mu.Unlock()
		}
	}
}
