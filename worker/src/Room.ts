import { DurableObject } from "cloudflare:workers";
import { loadEngine, type Engine } from "./engine";

// One online game. The rules, seats, disconnect timer and messages are all
// in C++ (kfchess::net::OnlineRoom); this class only moves bytes and time:
// sockets in and out, and a timer for the next thing the game has to do.

interface Outgoing {
  to: "all" | "white" | "black";
  msg: unknown;
}

const MAX_MESSAGE_LENGTH = 1000;

export class Room extends DurableObject<Env> {
  private engine?: Engine;
  private handle = 0; // 0: no game state yet
  private sockets: [WebSocket | null, WebSocket | null] = [null, null];
  private lastAdvance = 0;
  private timer?: ReturnType<typeof setTimeout>;

  async fetch(request: Request): Promise<Response> {
    if (request.headers.get("Upgrade") !== "websocket") {
      return new Response("Expected a WebSocket", { status: 426 });
    }
    this.engine ??= await loadEngine();
    if (this.handle === 0) {
      this.handle = this.engine.newRoom();
      this.lastAdvance = Date.now();
    }

    const { 0: client, 1: server } = new WebSocketPair();
    server.accept();
    this.catchUp();
    // /ws/K7QF?create opens a new room; without it, only an existing one can be joined.
    const create = new URL(request.url).searchParams.has("create");
    const seat = this.engine.join(this.handle, create);
    if (seat < 0) {
      server.send(this.engine.joinError());
      server.close(4000, "Not joined");
      this.dropIfEmpty();
      return new Response(null, { status: 101, webSocket: client });
    }

    this.sockets[seat] = server;
    server.addEventListener("message", (event) => {
      if (typeof event.data !== "string" || event.data.length > MAX_MESSAGE_LENGTH) return;
      this.catchUp();
      this.engine!.receive(this.handle, seat, event.data);
      this.flush();
    });
    server.addEventListener("close", () => this.disconnect(seat, server));
    server.addEventListener("error", () => this.disconnect(seat, server));
    this.flush();
    return new Response(null, { status: 101, webSocket: client });
  }

  private disconnect(seat: number, socket: WebSocket): void {
    if (this.sockets[seat] !== socket) return; // an old socket of a seat that was taken again
    this.sockets[seat] = null;
    this.catchUp();
    this.engine!.leave(this.handle, seat);
    if (!this.dropIfEmpty()) this.flush();
  }

  // Nobody left to play: drop the game, so the code is free again.
  private dropIfEmpty(): boolean {
    if (this.sockets.some((s) => s !== null)) return false;
    this.cancelTimer();
    this.engine!.freeRoom(this.handle);
    this.handle = 0;
    return true;
  }

  private cancelTimer(): void {
    if (this.timer !== undefined) clearTimeout(this.timer);
    this.timer = undefined;
  }

  // Lets the game catch up with the real time that passed since the last call.
  private catchUp(): void {
    const now = Date.now();
    const ms = now - this.lastAdvance;
    this.lastAdvance = now;
    if (ms > 0) this.engine!.advance(this.handle, ms);
  }

  // Sends what the game produced, then wakes up again when the next timer ends.
  private flush(): void {
    const outbox = JSON.parse(this.engine!.takeOutbox(this.handle)) as Outgoing[];
    for (const { to, msg } of outbox) {
      const text = JSON.stringify(msg);
      this.sockets.forEach((socket, seat) => {
        if (socket && (to === "all" || to === (seat === 0 ? "white" : "black"))) {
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
      this.timer = setTimeout(() => {
        this.timer = undefined;
        this.catchUp();
        this.flush();
      }, Math.max(next, 1));
    }
  }
}
