# ADR-002 — Window and presentation

Status: accepted, 4 December 2026; amended the same day (borderless full screen by default). Task: MvpPlan S0.5.

## Context

MvpPlan 3.9 settles most of the shape: one resizable window, per-monitor DPI awareness version 2 set in code, a borderless full-screen toggle, a flip-model swap chain with two frames in flight, no multisampling, redraw on input and events rather than continuously, and on a lost device: save, say so, exit. This records the choices stage 0 had to make inside that.

## Decision

- **Window.** `NeuronClient::Window`, a Win32 window of style `WS_OVERLAPPEDWINDOW`, sized in device-independent pixels on the monitor it opens on (1280 × 800 for the game), and resized to the rectangle Windows suggests on `WM_DPICHANGED`. Its Window object travels in a window property, not in `GWLP_USERDATA`, so that no integer is cast back into a pointer.
- **The game opens borderless full screen** (owner's decision, 4 December 2026): a `WS_POPUP` window covering the monitor it opens on, entered before the window is first shown so that it never flashes up windowed. F11 and Alt+Enter switch to the resizable window and back, and the window returns to its previous placement. DXGI's own Alt+Enter is switched off (`DXGI_MWA_NO_ALT_ENTER`): there is no exclusive full screen.
- **Drawing only when asked.** The loop blocks in `GetMessageW` and draws only after `WM_PAINT`, a resize, a DPI change or a full-screen toggle. A window left alone costs the GPU nothing, which matters on a tablet's battery (MvpPlan 3.9).
- **Device.** `NeuronClient::GraphicsDevice`: a DXGI 1.6 factory, the first hardware adapter by high-performance preference, feature level 11_0 at least, one direct queue and one fence. In Debug the D3D12 debug layer is switched on when it is installed; its absence is not an error.
- **Swap chain.** `NeuronClient::SwapChain`: `DXGI_SWAP_EFFECT_FLIP_DISCARD`, two buffers, `DXGI_FORMAT_R8G8B8A8_UNORM`, presented with sync interval 1. Each frame has its own command allocator and fence value, so the CPU waits only when it is about to reuse a frame the GPU has not finished. A resize waits for the GPU to go idle, then resizes the buffers.
- **A lost device** (`DXGI_ERROR_DEVICE_REMOVED` or `_RESET` from `Present`, or a removed reason on the device) ends the loop. The client shows a message box and exits with code 2. Once there is a run to save, it is saved before the message (MvpPlan 3.9); in stage 0 there is nothing to save. Recovering the device is not in the MVP.
- **Exit codes:** 0 normal; 1 the window or the device could not be created; 2 the device was lost.

## What it forecloses

- Exclusive full-screen mode and its display-mode changes.
- Continuous rendering. Anything animated (a moving map, a pulse) has to ask for its frames, which the map in stage 5 will.

## Done since

- **A touch button for full screen** (stage 2). MvpPlan 3.9 asks for one beside F11. It is the "Full screen" / "Window" button on the stage 2 workbench, next to the metrics readout, and it calls the same `ToggleFullScreen` that F11 and Alt+Enter do.

## Not yet done

- **The run on the tablet.** S0.5 is done when the game opens full screen, switches to a window and back, resizes, and closes cleanly on x64 and on the tablet. That needs a person at both machines.
