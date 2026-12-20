import { DurableObject } from "cloudflare:workers";
import { loadEngine, type Engine } from "./engine";

// One online game. The rules, seats, spectators, disconnect timer and
// messages are all in C++ (kfchess::net::OnlineRoom); this class only moves
// bytes and time: sockets in and out, and a timer for the next thing the
// game has to do.

interface Outgoing {
  to: "all" | number; // a peer id: 0 White, 1 Black, 2 and up a spectator
  msg: unknown;
}

const MAX_MESSAGE_LENGTH = 1000;

// Where the room gets time from. Tests swap in one they move by hand.
export interface Clock {
  now(): number;
  setTimer(callback: () => void, ms: number): unknown;
  clearTimer(timer: unknown): void;
}

export const realClock: Clock = {
  now: () => Date.now(),
  setTimer: (callback, ms) => setTimeout(callback, ms),
  clearTimer: (timer) => clearTimeout(timer as ReturnType<typeof setTimeout>),
};

export class Room extends DurableObject<Env> {
  clock: Clock = realClock;
  private engine?: Engine;
  private handle = 0; // 0: no game state yet
  private sockets = new Map<number, WebSocket>(); // by peer id
  private lastAdvance = 0;
  private timer?: unknown;

  async fetch(request: Request): Promise<Response> {
    if (request.headers.get("Upgrade") !== "websocket") {
      return new Response("Expected a WebSocket", { status: 426 });
    }
    this.engine ??= await loadEngine();
    if (this.handle === 0) {
      this.handle = this.engine.newRoom();
      this.lastAdvance = this.clock.now();
    }

    const { 0: client, 1: server } = new WebSocketPair();
    server.accept();
    this.catchUp();
    // /ws/K7QF?create opens a new room; without it, only an existing one can be joined.
    const create = new URL(request.url).searchParams.has("create");
    const peer = this.engine.join(this.handle, create);
    if (peer < 0) {
      server.send(this.engine.joinError());
      server.close(4000, "Not joined");
      this.dropIfEmpty();
      return new Response(null, { status: 101, webSocket: client });
    }

    this.sockets.set(peer, server);
    server.addEventListener("message", (event) => {
      if (typeof event.data !== "string" || event.data.length > MAX_MESSAGE_LENGTH) return;
      if (this.sockets.get(peer) !== server) return;
      this.catchUp();
      this.engine!.receive(this.handle, peer, event.data);
      this.flush();
    });
    server.addEventListener("close", () => this.disconnect(peer, server));
    server.addEventListener("error", () => this.disconnect(peer, server));
    this.flush();
    return new Response(null, { status: 101, webSocket: client });
  }

  private disconnect(peer: number, socket: WebSocket): void {
    if (this.sockets.get(peer) !== socket) return; // an old socket of a seat that was taken again
    this.sockets.delete(peer);
    this.catchUp();
    this.engine!.leave(this.handle, peer);
    this.flush();
    this.dropIfEmpty();
  }

  // No players left: close the spectators and drop the game, so the code is free again.
  private dropIfEmpty(): boolean {
    if (this.handle === 0 || !this.engine!.isEmpty(this.handle)) return false;
    for (const socket of this.sockets.values()) {
      try {
        socket.close(1000, "Room closed");
      } catch {
        // Already closing.
      }
    }
    this.sockets.clear();
    this.cancelTimer();
    this.engine!.freeRoom(this.handle);
    this.handle = 0;
    return true;
  }

  private cancelTimer(): void {
    if (this.timer !== undefined) this.clock.clearTimer(this.timer);
    this.timer = undefined;
  }

  // Lets the game catch up with the real time that passed since the last call.
  private catchUp(): void {
    const now = this.clock.now();
    const ms = now - this.lastAdvance;
    this.lastAdvance = now;
    if (ms > 0) this.engine!.advance(this.handle, ms);
  }

  // Sends what the game produced, then wakes up again when the next timer ends.
  private flush(): void {
    const outbox = JSON.parse(this.engine!.takeOutbox(this.handle)) as Outgoing[];
    for (const { to, msg } of outbox) {
      const text = JSON.stringify(msg);
      this.sockets.forEach((socket, peer) => {
        if (to === "all" || to === peer) {
          try {
            socket.send(text);
          } catch {
            // Closing already; its close event cleans up.
          }
        }
      });
    }

    this.cancelTimer();
    const next = this.engine!.nextEventMs(this.handle);
    if (next >= 0) {
      this.timer = this.clock.setTimer(() => {
        this.timer = undefined;
        this.catchUp();
        this.flush();
      }, Math.max(next, 1));
    }
  }
}
