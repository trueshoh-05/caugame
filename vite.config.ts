// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
import { defineConfig } from 'vite';

export default defineConfig({
  base: './',
  build: {
    chunkSizeWarningLimit: 2000,
  },
  server: { port: 5173 },
});
