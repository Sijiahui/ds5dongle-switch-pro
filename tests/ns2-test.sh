#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build-tests
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -DLOG_LEVEL=0 -Wno-unused-parameter -Isrc -Itests/stubs tests/ns2_bridge_test.c src/usb_wake.c src/switch_pro.c -lm -o build-tests/ns2-test
./build-tests/ns2-test
cc -std=c11 -Wall -Wextra -Werror -Wno-unused-parameter -DLOG_LEVEL=0 -fsanitize=address,undefined -Isrc -Itests/stubs tests/pro_audio_test.c src/ds5_usb_audio.c -o build-tests/pro-audio-test
./build-tests/pro-audio-test
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc tests/timeline_test.c src/switch_pro.c -lm -o build-tests/timeline-test
./build-tests/timeline-test
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -DLOG_LEVEL=0 -Isrc -Itests/stubs tests/short_test.c src/ds5_protocol.c -o build-tests/short-test
./build-tests/short-test
