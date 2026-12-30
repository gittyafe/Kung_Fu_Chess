import { exports } from "cloudflare:workers";
import { describe, expect, it } from "vitest";
import { connect, newCode, roomWithFakeClock, type Peer } from "./helpers";

// The whole online path: WebSocket -> Worker -> Room Durable Object -> C++
// room engine (WASM) -> back to every socket in the room.

const GRACE_MS = 20000; // OnlineRoom::kGraceMs
const SETTLE_MS = 10000; // longer than any move plus its rest

async function startedGame(code: string): Promise<{ white: Peer; black: Peer }> {
  const white = await connect(`/ws/${code}?create`);
  expect(await white.next("welcome")).toMatchObject({ color: "white" });
  await white.next("waiting");
  const black = await connect(`/ws/${code}`);
  expect(await black.next("welcome")).toMatchObject({ color: "black" });
  await white.next("start");
  await black.next("start");
  return { white, black };
}

describe("creating and joining", () => {
  it("refuses to join a room nobody created", async () => {
    const code = newCode();
    const peer = await connect(`/ws/${code}`);
    await peer.next("no_such_room");
    await peer.waitClosed();
  });

  it("refuses to create a room that is in use", async () => {
    const code = newCode();
    await connect(`/ws/${code}?create`);
    const second = await connect(`/ws/${code}?create`);
    await second.next("room_taken");
    await second.waitClosed();
  });

  it("gives the two players opposite colors and starts the game", async () => {
    await startedGame(newCode());
  });

  it("frees the code when everybody leaves", async () => {
    const code = newCode();
    const { white, black } = await startedGame(code);
    white.close();
    black.close();
    const again = await connect(`/ws/${code}?create`);
    expect(await again.next("welcome")).toMatchObject({ color: "white" });
  });
});

describe("playing", () => {
  it("sends a move to both players", async () => {
    const code = newCode();
    const room = await roomWithFakeClock(code);
    const { white, black } = await startedGame(code);

    white.send({ type: "move", from: "e7", to: "e5" });
    await room.tick(SETTLE_MS); // a move is announced when the piece lands
    const expected = { type: "move", color: "white", from: "e7", to: "e5" };
    expect(await black.next("move")).toMatchObject(expected);
    expect(await white.next("move")).toMatchObject(expected);
  });

  it("ignores an illegal move and a move of the other side's piece", async () => {
    const code = newCode();
    const room = await roomWithFakeClock(code);
    const { white, black } = await startedGame(code);

    white.send({ type: "move", from: "e7", to: "e2" }); // a pawn can't go that far
    await white.next("rejected");
    white.send({ type: "move", from: "d2", to: "d4" }); // a black pawn
    expect(await white.next("rejected")).toMatchObject({ reason: "not_your_piece" });
    white.send({ type: "move", from: "g8", to: "f6" }); // a knight: legal
    await room.tick(SETTLE_MS);
    expect(await black.next("move")).toMatchObject({ from: "g8", to: "f6" });
  });

  it("ends the game when a king is captured", async () => {
    const code = newCode();
    const room = await roomWithFakeClock(code);
    const { white, black } = await startedGame(code);

    // Open a diagonal for the queen, then walk it to the black king.
    for (const [from, to] of [["d7", "d5"], ["e8", "a4"], ["a4", "c2"], ["c2", "d1"]]) {
      white.send({ type: "move", from, to });
      await room.tick(SETTLE_MS);
      await black.next("move");
    }
    expect(await white.next("game_over")).toMatchObject({ winner: "white", reason: "king" });
    expect(await black.next("game_over")).toMatchObject({ winner: "white" });
  });
});

describe("jumps and bad input", () => {
  it("captures an attacker that lands on a jumping piece", async () => {
    const code = newCode();
    const room = await roomWithFakeClock(code);
    const { white, black } = await startedGame(code);
    white.send({ type: "move", from: "e7", to: "e5" });
    black.send({ type: "move", from: "d2", to: "d4" });
    await room.tick(SETTLE_MS);

    white.send({ type: "move", from: "e5", to: "d4" });
    await room.tick(500);
    black.send({ type: "jump", square: "d4" });
    await room.tick(1000);
    expect(await white.next("capture")).toMatchObject({ piece: "P", by: "black", color: "white" });
  });

  it("survives garbage and oversized messages", async () => {
    const code = newCode();
    const room = await roomWithFakeClock(code);
    const { white, black } = await startedGame(code);

    white.sendRaw("not json");
    white.sendRaw(JSON.stringify({ type: "move", from: "e7", to: "e5", padding: "x".repeat(2000) }));
    white.send({ type: "move", from: "g8", to: "f6" });
    await room.tick(SETTLE_MS);
    expect(await black.next("move")).toMatchObject({ from: "g8", to: "f6" }); // the oversized one was dropped
  });

  it("answers a plain request for a room with 426", async () => {
    const response = await exports.default.fetch(`http://test/ws/${newCode()}`);
    expect(response.status).toBe(426);
  });
});

describe("spectators", () => {
  it("lets a third visitor watch, with the game so far", async () => {
    const code = newCode();
    const room = await roomWithFakeClock(code);
    const { white, black } = await startedGame(code);
    white.send({ type: "move", from: "e7", to: "e5" });
    await room.tick(SETTLE_MS);
    await black.next("move");

    const watcher = await connect(`/ws/${code}`);
    await watcher.next("watching");
    await watcher.next("start");
    expect(await watcher.next("move")).toMatchObject({ from: "e7", to: "e5" }); // from the history
    await watcher.next("state");

    black.send({ type: "move", from: "d2", to: "d3" });
    await room.tick(SETTLE_MS);
    expect(await watcher.next("move")).toMatchObject({ color: "black", from: "d2", to: "d3" });
  });

  it("doesn't let a spectator move", async () => {
    const code = newCode();
    await startedGame(code);
    const watcher = await connect(`/ws/${code}`);
    await watcher.next("watching");

    watcher.send({ type: "move", from: "e7", to: "e5" });
    expect(await watcher.next("rejected")).toMatchObject({ reason: "spectator" });
  });

  it("closes the room for spectators when both players leave", async () => {
    const code = newCode();
    const { white, black } = await startedGame(code);
    const watcher = await connect(`/ws/${code}`);
    await watcher.next("watching");

    white.close();
    black.close();
    await watcher.next("room_closed");
    await watcher.waitClosed();
  });
});

describe("leaving and coming back", () => {
  it("gives the win to the one who stayed when the other doesn't come back", async () => {
    const code = newCode();
    const room = await roomWithFakeClock(code);
    const { white, black } = await startedGame(code);

    black.close();
    expect(await white.next("opponent_left")).toMatchObject({ graceMs: GRACE_MS });
    await room.tick(GRACE_MS - 1000);
    expect(white.pending().some((m) => m.type === "game_over")).toBe(false);

    await room.tick(1000);
    expect(await white.next("game_over")).toMatchObject({ winner: "white", reason: "disconnect" });
  });

  it("gives the seat back to a player who returns in time", async () => {
    const code = newCode();
    const room = await roomWithFakeClock(code);
    const { white, black } = await startedGame(code);

    black.close();
    await white.next("opponent_left");
    await room.tick(GRACE_MS / 2);
    const back = await connect(`/ws/${code}`);
    expect(await back.next("welcome")).toMatchObject({ color: "black" });
    await back.next("start");
    await white.next("opponent_back");

    await room.tick(GRACE_MS);
    expect(white.pending().some((m) => m.type === "game_over")).toBe(false);
  });

  it("starts a rematch when both players ask", async () => {
    const code = newCode();
    const room = await roomWithFakeClock(code);
    const { white, black } = await startedGame(code);
    black.close();
    await room.tick(GRACE_MS);
    await white.next("game_over");

    // Black comes back to the finished game, and both want another.
    const back = await connect(`/ws/${code}`);
    await back.next("game_over");
    back.send({ type: "rematch" });
    await white.next("rematch_offer");
    white.send({ type: "rematch" });
    await white.next("start");
    await back.next("start");
  });
});
