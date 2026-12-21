package wire

import "testing"

func TestLobbyMessages(t *testing.T) {
	for _, room := range []string{"open", "bay", "basin", "ABCDE23456"} {
		if !ValidRoom(room) || !ValidHello(room, "TIDELINE-11") || ValidHello(room, "TIDELINE-11 QUICK") {
			t.Fatal(room)
		}
	}
	if !ValidHello("quick", "TIDELINE-11 QUICK") || ValidHello("quick", "TIDELINE-11") {
		t.Fatal("wrong matchmaking greeting")
	}
	for _, room := range []string{"", "new", "localhost", "ABCDE01234", "ABCDEF23456", "open\n"} {
		if ValidRoom(room) {
			t.Fatalf("invalid room accepted %q", room)
		}
	}
	const ticket = "00112233445566778899aabbccddeeff"
	if !ValidHello("open", "RESUME11 "+ticket) || !ValidHello("open", "TIDELINE-11 "+ticket+" 1 0 124") ||
		ValidHello("open", "TIDELINE-10") || ValidHello("open", "TIDELINE-11\nV 1") {
		t.Fatal("unexpected resume or version handling")
	}
	for _, order := range []string{"H", "V 0", "V 1", "6 234 0 92"} {
		if !ValidOrder(order) || ValidOrder(order+"\nH") {
			t.Fatalf("expected one order per message %q", order)
		}
	}
}
