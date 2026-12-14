import { createSocket } from "node:dgram";
import { defineConfig, type Plugin } from "vite";

const SIM_PORT = 9780; // lpd_room_sim sends where the drone is to this port

// Passes the simulated room's messages (UDP) on to live.html, which can't receive UDP itself.
function liveRoom(): Plugin {
  return {
    name: "live-room",
    configureServer(server) {
      const socket = createSocket("udp4");
      socket.on("message", (message) => server.ws.send("room:now", JSON.parse(message.toString())));
      socket.on("error", (error) => server.config.logger.warn(`No live room: ${error.message}`));
      socket.bind(SIM_PORT, "127.0.0.1");
      server.httpServer?.on("close", () => socket.close());
    },
  };
}

export default defineConfig({
  plugins: [liveRoom()],
  server: { port: 5173, open: true },
});
