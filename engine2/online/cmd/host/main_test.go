package main

import (
	"encoding/json"
	"net/http/httptest"
	"os"
	"path/filepath"
	"strings"
	"testing"
	"time"

	"github.com/faisal0788/aurora/engine2/online/internal/wire"
)

func TestRoomLifetime(t *testing.T) {
	const code = "ABCDEFG234"
	now := time.Now()
	w := &worker{users: 1, idle: now}
	if w.expired(code, now.Add(time.Hour)) {
		t.Fatal("an occupied room expired")
	}
	w.users = 0
	if !w.expired(code, now) {
		t.Fatal("cancelled invitation still reserves a slot")
	}
	w.playing.Store(true)
	if w.expired(code, now.Add(60*time.Second)) || !w.expired(code, now.Add(76*time.Second)) {
		t.Fatal("match must allow time for reconnect and then release the slot")
	}
	if w.expired("quick", now.Add(time.Hour)) {
		t.Fatal("quick match must stay available")
	}
}

func TestPublicDirectory(t *testing.T) {
	const code = "ABCDEFG234"
	now := time.Now()
	g := gateway{pool: &pool{rooms: map[string]*worker{
		"quick": {idle: now}, "open": {users: 1}, "basin": {users: 4}, code: {users: 1},
	}}}
	g.pool.rooms["basin"].playing.Store(true)
	t.Chdir(t.TempDir())
	get := func(path string) *httptest.ResponseRecorder {
		r := httptest.NewRecorder()
		g.ServeHTTP(r, httptest.NewRequest("GET", wire.Path+path, nil))
		if strings.Contains(r.Body.String(), code) || r.Header().Get("Cache-Control") != "no-store" {
			t.Fatalf("unexpected exposure of room state at %q", path)
		}
		return r
	}
	r := get("/status")
	var info struct {
		Online   bool
		Protocol int
		Rooms    []struct {
			ID                string
			Capacity, Players int
			Playing           bool
		}
	}
	if r.Code != 200 || json.Unmarshal(r.Body.Bytes(), &info) != nil || !info.Online || info.Protocol != 11 ||
		len(info.Rooms) != 3 || info.Rooms[0].ID != "open" || info.Rooms[0].Players != 1 ||
		info.Rooms[1].ID != "bay" || info.Rooms[1].Players != 0 ||
		info.Rooms[2].ID != "basin" || info.Rooms[2].Capacity != 4 || !info.Rooms[2].Playing {
		t.Fatal(r.Body.String())
	}
	if err := os.Mkdir("downloads", 0700); err != nil {
		t.Fatal(err)
	}
	for _, name := range packages {
		if downloadsReady() || get("/downloads/"+packages[0]).Code != 404 {
			t.Fatal("incomplete release available")
		}
		if err := os.WriteFile(filepath.Join("downloads", name), []byte("test"), 0600); err != nil {
			t.Fatal(err)
		}
	}
	page := get("").Body.String()
	for _, name := range packages {
		if !strings.Contains(page, "/downloads/"+name) || get("/downloads/"+name).Code != 200 {
			t.Fatal("missing download", name)
		}
	}
	for _, name := range []string{"tideline-network", "host", "../coast.webp", "something.zip"} {
		if get("/downloads/"+name).Code != 404 {
			t.Fatal("unexpected download", name)
		}
	}
}
