export { Room } from "./Room";

// Room codes are 4 letters or digits, e.g. /ws/K7QF.
const ROOM_PATH = /^\/ws\/([A-Z0-9]{4})$/;

export default {
  async fetch(request, env): Promise<Response> {
    const match = ROOM_PATH.exec(new URL(request.url).pathname);
    if (match) {
      // The same code always reaches the same Durable Object, wherever the players are.
      const room = env.ROOMS.get(env.ROOMS.idFromName(match[1]));
      return room.fetch(request);
    }
    return env.ASSETS.fetch(request);
  },
} satisfies ExportedHandler<Env>;
