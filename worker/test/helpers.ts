import { env, exports } from "cloudflare:workers";
import { runInDurableObject } from "cloudflare:test";
import type { Clock, Room } from "../src/Room";

export interface Message {
  type: string;
  [field: string]: unknown;
}

const WAIT_MS = 2000;

// One browser tab: a WebSocket to /ws/<code>, and the messages it got.
export class Peer {
  private received: Message[] = [];
  private wake?: () => void;
  closed = false;

  constructor(private socket: WebSocket) {
    socket.accept();
    socket.addEventListener("message", (event) => {
      this.received.push(JSON.parse(event.data as string) as Message);
      this.wake?.();
    });
    socket.addEventListener("close", () => {
      this.closed = true;
      this.wake?.();
    });
  }

  send(message: Message): void {
    this.socket.send(JSON.stringify(message));
  }

  sendRaw(text: string): void {
    this.socket.send(text);
  }

  close(): void {
    this.socket.close(1000, "Bye");
  }

  // The next message of this type; the ones before it are dropped.
  async next(type: string): Promise<Message> {
    const deadline = Date.now() + WAIT_MS;
    for (;;) {
      const index = this.received.findIndex((m) => m.type === type);
      if (index >= 0) {
        const [message] = this.received.splice(0, index + 1).slice(-1);
        return message!;
      }
      if (Date.now() > deadline) {
        throw new Error(`No "${type}" message; got ${JSON.stringify(this.received.map((m) => m.type))}`);
      }
      await this.waitForAnything(deadline - Date.now());
    }
  }

  // Everything received so far, without waiting.
  pending(): Message[] {
    return [...this.received];
  }

  async waitClosed(): Promise<void> {
    const deadline = Date.now() + WAIT_MS;
    while (!this.closed) {
      if (Date.now() > deadline) throw new Error("The socket stayed open");
      await this.waitForAnything(deadline - Date.now());
    }
  }

  private waitForAnything(ms: number): Promise<void> {
    return new Promise((resolve) => {
      const timer = setTimeout(resolve, Math.max(ms, 0));
      this.wake = () => {
        clearTimeout(timer);
        this.wake = undefined;
        resolve();
      };
    });
  }
}

export async function connect(path: string): Promise<Peer> {
  const response = await exports.default.fetch(`http://test${path}`, { headers: { Upgrade: "websocket" } });
  if (response.webSocket === null) {
    throw new Error(`No WebSocket for ${path}: ${response.status}`);
  }
  return new Peer(response.webSocket);
}

// Time that moves only when a test says so; due timers run in order.
export class FakeClock implements Clock {
  private time = 0;
  private timers = new Map<number, { at: number; callback: () => void }>();
  private nextId = 1;

  now(): number {
    return this.time;
  }

  setTimer(callback: () => void, ms: number): unknown {
    const id = this.nextId++;
    this.timers.set(id, { at: this.time + ms, callback });
    return id;
  }

  clearTimer(timer: unknown): void {
    this.timers.delete(timer as number);
  }

  tick(ms: number): void {
    const end = this.time + ms;
    for (;;) {
      let soonest: [number, { at: number; callback: () => void }] | undefined;
      for (const entry of this.timers) {
        if (entry[1].at <= end && (soonest === undefined || entry[1].at < soonest[1].at)) soonest = entry;
      }
      if (soonest === undefined) break;
      this.timers.delete(soonest[0]);
      this.time = soonest[1].at;
      soonest[1].callback();
    }
    this.time = end;
  }
}

// A room with a fake clock, and a way to move its time.
export async function roomWithFakeClock(code: string): Promise<{ tick(ms: number): Promise<void> }> {
  const stub = env.ROOMS.get(env.ROOMS.idFromName(code));
  const clock = new FakeClock();
  await runInDurableObject(stub, (room: Room) => {
    room.clock = clock;
  });
  return { tick: (ms) => runInDurableObject(stub, () => clock.tick(ms)) };
}

let counter = 0;

// A fresh room code for each test, so tests never share a room.
export function newCode(): string {
  counter += 1;
  return `T${counter.toString(36).toUpperCase().padStart(3, "0")}`;
}
