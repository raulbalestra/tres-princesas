# Convenience wrapper. The real build runs inside Docker (see scripts/).
.PHONY: setup assets build debug deploy run package ftp clean netlog
setup:   ; scripts/setup.sh
assets:  ; scripts/assets.sh
build:   ; scripts/build.sh
debug:   ; scripts/debug.sh
deploy:  ; scripts/deploy.sh
run:     ; scripts/build-and-run.sh
package: ; scripts/package.sh
ftp:     ; scripts/ftp-upload.sh
netlog:  ; python3 tools/netlog.py
clean:   ; scripts/build.sh clean
