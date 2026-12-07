# Reproducible build image for "As Três Princesas".
# Base: official devkitPro PPC toolchain (libogc, wiiuse, portlibs: libpng, zlib, freetype, ...).
# Adds: GRRLIB v4.6.1 (MIT), vendored in vendor/GRRLIB and pinned by git tag.
FROM devkitpro/devkitppc:latest

COPY vendor/GRRLIB /tmp/GRRLIB
RUN cd /tmp/GRRLIB/GRRLIB \
 && make PLATFORM=wii clean all install \
 && rm -rf /tmp/GRRLIB

WORKDIR /project
