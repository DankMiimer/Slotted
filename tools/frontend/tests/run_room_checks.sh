#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
out="$root/build/slotted-phase3/room-checks"
mkdir -p "$out"

g++ -O2 -std=c++14 -Wall -Wextra \
    -I"$root/tools/frontend/overlay/es-app/src/components" \
    "$root/tools/frontend/tests/display_profile.cpp" -o "$out/display-profile"
"$out/display-profile"

g++ -O2 -std=c++14 -Wall -Wextra \
    -I"$root/tools/frontend/overlay/es-app/src/components" \
    "$root/tools/frontend/tests/label_paths.cpp" -o "$out/label-paths"
"$out/label-paths"

g++ -O2 -std=c++14 -Wall -Wextra -pthread \
    -I"$root/tools/frontend/overlay/es-core/src" \
    "$root/tools/frontend/tests/status_snapshot.cpp" -o "$out/status-snapshot"
"$out/status-snapshot"

g++ -O2 -std=c++14 -Wall -Wextra -pthread \
    -I"$root/tools/frontend/overlay/es-core/src" \
    "$root/tools/frontend/tests/frame_activity.cpp" -o "$out/frame-activity"
"$out/frame-activity"

g++ -O2 -std=c++14 -Wall -Wextra -pthread \
    -I"$root/tools/frontend/overlay/es-app/src/components" \
    "$root/tools/frontend/tests/asset_pool.cpp" -o "$out/asset-pool"
"$out/asset-pool"
g++ -O2 -std=c++14 -Wall -Wextra \
    -I"$root/tools/frontend/overlay/es-app/src/components" \
    "$root/tools/frontend/tests/resource_budget.cpp" -o "$out/resource-budget"
"$out/resource-budget"

g++ -O2 -std=c++14 -Wall -Wextra \
    -I"$root/tools/frontend/overlay/es-app/src/components" \
    "$root/tools/frontend/tests/gpu_timing.cpp" -o "$out/gpu-timing"
"$out/gpu-timing"

g++ -O2 -std=c++14 -Wall -Wextra -Wno-misleading-indentation -pthread \
    -I"$root/tools/frontend/overlay/es-app/src/components" \
    "$root/tools/frontend/tests/label_cache.cpp" -o "$out/label-cache"
"$out/label-cache" "$out/label-revision-fixture"
g++ -O2 -std=c++14 -Wall -Wextra -Wno-misleading-indentation -pthread \
    -I"$root/tools/frontend/overlay/es-app/src/components" \
    "$root/tools/frontend/tests/decode_queue.cpp" -o "$out/decode-queue"
"$out/decode-queue"
g++ -O2 -std=c++14 -Wall -Wextra -Wno-misleading-indentation \
    -I"$root/tools/frontend/overlay/es-app/src/components" \
    "$root/tools/frontend/tests/image_footprint.cpp" -o "$out/image-footprint"
"$out/image-footprint" "$out/forecast-fixture.bin"
g++ -O2 -std=c++14 -Wall -Wextra -Wno-misleading-indentation \
    -I"$root/tools/frontend/overlay/es-app/src/components" \
    "$root/tools/frontend/tests/pixel_cache.cpp" -ldl -o "$out/pixel-cache"
"$out/pixel-cache" --no-crypto
"$out/pixel-cache" "$out/pixel-cache-fixture"
g++ -O2 -std=c++14 -Wall -Wextra -Wno-misleading-indentation \
    -I"$root/tools/frontend" -I"$root/tools/frontend/overlay/es-app/src/components" \
    "$root/tools/frontend/tests/room_session.cpp" -o "$out/room-session"
"$out/room-session" "$out/roundtrip-invalid-after-test.world"
g++ -O2 -std=c++14 -Wall -Wextra "$root/tools/frontend/tests/state.cpp" -o "$out/state"
"$out/state"
g++ -O2 -std=c++14 -Wall -Wextra -Wno-misleading-indentation \
    -I"$root/tools/frontend/overlay/es-app/src/components" \
    "$root/tools/frontend/tests/system_flight.cpp" -o "$out/system-flight"
"$out/system-flight"
python3 "$root/tools/frontend/tests/world_navigation.py"
