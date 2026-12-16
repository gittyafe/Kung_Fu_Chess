declare module "*.wasm" {
  const module: WebAssembly.Module;
  export default module;
}

declare module "*/kfchess_server.mjs" {
  interface EmscriptenModule {
    cwrap(name: string, returns: "number" | "string" | null, args: string[]): (...args: unknown[]) => unknown;
  }
  export default function createModule(options: {
    instantiateWasm(
      imports: WebAssembly.Imports,
      done: (instance: WebAssembly.Instance) => void,
    ): object;
  }): Promise<EmscriptenModule>;
}
