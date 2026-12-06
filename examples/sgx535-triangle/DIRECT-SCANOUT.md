# Direct scanout is not established for the October triangle

The October render wrote to a private 32×32 SGX color object. The existing
kernel entry copies the readback into `color_bytes` and returns that data,
not a retained GEM handle or KMS framebuffer. The physical display test used
a different buffer owned by Xorg. See the
[display ownership comparison](../../docs/phase8/display-publication-20261006.md)
and the [tested presentation path](../../docs/reproduction/DISPLAY.md).

A new SGX-to-KMS experiment must show that the display engine scans out the
same backing store the SGX wrote, without CPU readback, a blit into another
buffer, or Xorg composition. In particular:

1. Select a buffer whose format, dimensions, pitch and placement are accepted
   by both SGX rendering and the target KMS plane. Do not assume the historical
   32×32 render target can be used as an LVDS primary-plane framebuffer.
2. Keep that buffer pinned through rendering and scanout. Wait for the SGX
   render to retire before presenting it, and keep it alive until the display
   engine has switched away. Do not reuse the one-shot client's private
   allocation as though it exported that lifetime.
3. On a dedicated test boot, verify the display owner and preserve the
   previous mode. Record the render destination, the KMS framebuffer and
   backing identity, the completed presentation, and physical visibility.
   Restore the previous display state before releasing the buffer.

The published example does not implement this buffer handoff. It intentionally
offers no live KMS command or CPU-copy substitute labeled as direct scanout.
