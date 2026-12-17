// Aurora Online. With no arguments, open a local room launcher. The same
// executable runs a headless self-hosted rendezvous and relay with "serve".
package main

import (
	"context"
	"errors"
	"flag"
	"fmt"
	"net"
	"os"
	"os/exec"
	"os/signal"
	"path/filepath"
	"runtime"
	"strings"
)

const defaultServer = "127.0.0.1:48113"

type options struct {
	Server, Code string
	Host, Relay  bool
}

func (o options) resolve() (string, id, byte, error) {
	server := strings.TrimSpace(o.Server)
	if server == "" {
		return "", id{}, 0, errors.New("enter the room server address")
	}
	if !strings.Contains(server, ":") {
		server = net.JoinHostPort(server, "48113")
	}
	var flags byte
	if o.Host {
		flags |= hostFlag
	}
	if o.Relay {
		flags |= relayFlag
	}
	if o.Host && o.Code == "" {
		return server, randomID(), flags, nil
	}
	k, e := invite(o.Code)
	return server, k, flags, e
}

func gameCommand(args []string, local string) (*exec.Cmd, error) {
	var cmd *exec.Cmd
	if len(args) > 0 {
		cmd = exec.Command(args[0], args[1:]...)
	} else {
		file, e := os.Executable()
		if e != nil {
			return nil, e
		}
		root := filepath.Dir(file)
		if runtime.GOOS == "windows" {
			cmd = exec.Command(filepath.Join(root, "work", "aurora", "aurora.exe"), "--run", "--game", filepath.Join(root, "runtime", "host", "game"), "--mod", "Aurora")
			cmd.Env = append(os.Environ(), "AURORA_ART="+filepath.Join(root, "app", "summit.png"), "AURORA_3D=1", "SDL_RENDER_DRIVER=opengl")
		} else {
			cmd = exec.Command(filepath.Join(root, "Play Aurora"))
		}
		cmd.Dir = root
	}
	if cmd.Env == nil {
		cmd.Env = os.Environ()
	}
	cmd.Env = append(cmd.Env, "AURORA_ROOM="+local)
	cmd.Stdout = os.Stdout
	cmd.Stderr = os.Stderr
	return cmd, nil
}

func run(ctx context.Context, args []string) error {
	mode := "play"
	if len(args) > 0 {
		mode = args[0]
		args = args[1:]
	}
	f := flag.NewFlagSet(mode, flag.ContinueOnError)
	switch mode {
	case "serve":
		addr := f.String("listen", defaultServer, "IPv4 UDP bind address")
		limit := f.Int("rooms", 64, "maximum simultaneous rooms")
		if e := f.Parse(args); e != nil {
			return e
		}
		if f.NArg() != 0 {
			return errors.New("unexpected server arguments")
		}
		return serve(ctx, *addr, *limit)
	case "host", "join", "play":
		server := f.String("server", defaultServer, "room server hostname[:port]")
		relay := f.Bool("relay-only", false, "keep player addresses private from peers")
		if e := f.Parse(args); e != nil {
			return e
		}
		if mode == "play" {
			return launcher(ctx, *server, *relay, f.Args())
		}
		o := options{*server, os.Getenv("AURORA_INVITE"), mode == "host", *relay}
		os.Unsetenv("AURORA_INVITE")
		addr, key, flags, e := o.resolve()
		if e != nil {
			return e
		}
		ctx, stop := context.WithCancel(ctx)
		defer stop()
		result := make(chan error, 1)
		started := false
		e = connect(ctx, addr, key, flags, func(local string) {
			if o.Host && o.Code == "" {
				fmt.Println("Private invite", key.String())
			}
			started = true
			go func() {
				cmd, e := gameCommand(f.Args(), local)
				if e == nil {
					e = cmd.Run()
				}
				result <- e
				stop()
			}()
		}, func(status) {})
		if started && e == nil {
			select {
			case e = <-result:
			default:
			}
		}
		return e
	default:
		return errors.New("use play, host, join or serve (add -h for options)")
	}
}

func main() {
	ctx, stop := signal.NotifyContext(context.Background(), os.Interrupt)
	defer stop()
	if e := run(ctx, os.Args[1:]); e != nil && e != flag.ErrHelp {
		fmt.Fprintln(os.Stderr, "Aurora Online:", e)
		os.Exit(1)
	}
}
