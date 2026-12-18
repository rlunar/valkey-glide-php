# PHPRedis parity plan

Branch: `feature/phpredis` (based on `upstream/main` 38e8c62).
Reference: phpredis `develop` stubs (`redis.stub.php`, `redis_cluster.stub.php`).
Method: lowercase method-name diff of `public function` declarations, stubs only.
Standalone: 308 PHPRedis methods, 298 here. Cluster: 274 PHPRedis, 293 here.
Names are matched case-insensitively. Signature, return-type and behavior parity are NOT yet checked (Phase 6).

## Build on Amazon Linux 2023 (aarch64)

Run each step on the cloud desktop, from the repo root unless noted. Times are estimates.

1. Install packages (2 min). PHP 8.3 is the lowest version with `class_alias()` support for internal classes:
   `sudo dnf install -y php8.3-cli php8.3-devel php8.3-bcmath protobuf-c-devel protobuf-c-compiler libffi-devel openssl-devel gcc gcc-c++ make autoconf automake pkgconf composer git python3 unzip cmake perl`
2. Install `cbindgen` (3 min): `cargo install cbindgen`
3. Install protoc 3.20.3 (1 min). The AL2023 package is 3.19.6, below the 3.20.0 minimum, and only `make test` needs it:

   ```bash
   curl -LO https://github.com/protocolbuffers/protobuf/releases/download/v3.20.3/protoc-3.20.3-linux-aarch_64.zip
   unzip protoc-3.20.3-linux-aarch_64.zip -d $HOME/.local
   export PATH="$HOME/.local/bin:$PATH"
   protoc --version
   ```

   If `protoc-gen` conflicts with the dnf `protobuf-compiler`, do not install that package.
4. Fetch the submodule (1 min): `git submodule update --init --recursive`
5. Build the FFI library (10 to 20 min):

   ```bash
   python3 utils/patch_proto_and_rust.py
   cd valkey-glide/ffi && GLIDE_NAME=GlidePHP GLIDE_VERSION=1.2.0 cargo build --release --locked && cd ../..
   ```

6. Build the extension (2 min):

   ```bash
   phpize
   ./configure --enable-valkey-glide
   make build-modules-pre
   make
   ```

   Result: `modules/valkey_glide.so`. Check with `php -n -d extension=./modules/valkey_glide.so -m | grep valkey`.
7. Test prerequisites (2 min):

   ```bash
   composer install --no-interaction --prefer-dist
   protoc --proto_path=./valkey-glide/glide-core/src/protobuf --php_out=./tests/ ./valkey-glide/glide-core/src/protobuf/connection_request.proto
   ```

8. Needs `valkey-server` on PATH for `make test` (check `which valkey-server`). Stop servers after with `tests/stop-servers.sh`.
9. Lint: `./lint.sh` (needs `composer install` from step 7).

## Local test servers (valkey/valkey:9-alpine)

Test against the latest `valkey/valkey:9-alpine` image, not a pinned version or host binaries.
The default `make test` ports (6379, 7001-7006) are taken by other projects on this machine, so use:

- Standalone: `127.0.0.1:6390`
- Cluster: `127.0.0.1:7501-7503` (3 primaries)

`.kiro/valkey-test-containers.sh up|down` (gitignored) starts and stops them. It uses podman if installed, else docker.

Run a suite: `php -n -d extension=./modules/valkey_glide.so tests/TestValkeyGlide.php --class=ValkeyGlideTest --test=<substring> --port=6390`

`ValkeyGlideClusterTest` hardcodes port 7001, so cluster checks use a short script against 7501 until that is fixed.

## Rules for every phase

- Follow "Command Implementation Flow" in AGENTS.md (stub, helper, macro, tests).
- One PR per phase. Conventional commit: `feat(php): ...`. Sign off with `git commit -s`.
- Add tests in `tests/` for standalone and cluster. Build and `./lint.sh` before each commit.
- Before each phase, check the command exists in glide-core (`valkey-glide/glide-core`, `ffi/`). If not, use `customCommand` or defer.

## Phase 0: verify the diff (DONE)

Built the extension on AL2023 and compared `ReflectionClass` methods against the phpredis stub names. The list matches the stub diff exactly.

Corrections to the list:

- `current`, `key`, `next`, `rewind`, `valid` belong to phpredis `RedisBlessScanIterator`, not `Redis`. Dropped.
- `auth` appears only as a connect-option name in the stub, not a method (verify against phpredis `Redis::auth`; it does exist upstream, so keep it in Phase 2).
- `bless` and `bitrangeintarray` are new Redis 8 commands. Move to the Redis-only skip list (Phase 5).
- `lmovem`/`blmovem`, `lget` (cluster, a `lindex` alias) and `decrbyfloat` (cluster) are real phpredis methods. `lget` and `decrbyfloat` go to Phase 1.

## Phase 1: legacy and alias methods (about 1 day, low risk)

Implementation: pure aliases use `@alias ValkeyGlide::<target>` in the stub (gen_stub emits `ZEND_MALIAS`), so no C change. Add a C helper only where the command differs (`georadius*`, `sort*`, `slaveOf`).
Acceptance: each method exists on the class, returns what its target returns, has a test in `tests/`.

Standalone and cluster unless noted.

1. `delete` (alias of `del`), `keys` (check the name is missing in code, not just stub)
2. `rpoplpush`, `brpoplpush`
3. `zRevRange`, `zRevRangeByLex`
4. `georadius`, `georadius_ro`, `georadiusbymember`, `georadiusbymember_ro` (map to `geoSearch`/`geoSearchStore` where glide-core lacks them)
5. `sortAsc`, `sortDesc`, `sortAscAlpha`, `sortDescAlpha` (standalone only)
6. `slaveOf` (standalone only; name it per `amazon-builder-inclusivity-scanner` in any new comment)
7. `decrByFloat`, `lGet` (cluster; `lGet` is a deprecated `lIndex` alias)

## Phase 2: connection and client introspection (about 1 day)

1. `getHost`, `getPort`, `getAuth`, `getDbNum`, `getMode`, `getPersistentId`
2. `getTimeout`, `getReadTimeout`
3. `isConnected`, `reconnect`, `open`, `popen`
4. `getTransferredBytes`, `clearTransferredBytes`
5. `serverName`, `serverVersion`
6. Cluster: `_masters`, `_redir` (only if they map to glide topology)

## Phase 3: serialization helpers (about 1 day)

1. `_serialize`, `_unserialize`
2. `_pack`, `_unpack`
3. `_compress`, `_uncompress`
4. Cluster counterparts.
Check the existing `OPT_SERIALIZER` / `OPT_COMPRESSION` code paths and reuse them.

## Phase 4: server and admin commands (about 2 days)

Note: `ssubscribe`/`sunsubscribe` are a `TODO` in `valkey_glide.stub.php:3958`. A branch `origin/feature/sharded-pubsub` exists on the fork; check it before starting.
Acceptance: each command works standalone and (where PHPRedis has it) cluster, with tests. Commands the server disables in tests are skipped, not failed.

1. `role`, `swapdb`, `slowlog`
2. `acl`, `command`, `debug`
3. `waitaof`, cluster `wait`
4. Cluster `cluster` (sub-command dispatcher)
5. `ssubscribe`, `sunsubscribe` (standalone; cluster already has them)

## Phase 5: new commands (Valkey-supported only)

Decided: skip Redis-only commands and document them. Per command, check that Valkey supports it before implementing.

| Group | Methods | Likely Valkey support |
|---|---|---|
| Set/list | `sdiffcard`, `sunioncard`, `saddarray`, `lmovem`, `blmovem` | check |
| Hash/string | `getWithMeta`, `hgetWithMeta`, `himport`, `msetex`, `increx`, `gcra`, `digest`, `_digest` | check, many Redis 8 only |
| Expire | `expireMember`, `expireMemberAt` | check |
| Streams | `xackdel`, `xdelex` | check |
| Vector sets | `vadd`, `vcard`, `vdim`, `vemb`, `vgetattr`, `vinfo`, `vismember`, `vlinks`, `vrandmember`, `vrange`, `vrem`, `vsetattr`, `vsim` | Redis-only (Valkey uses valkey-search); likely skip |

## Phase 6: signature and behavior audit (about 2 days)

1. For every shared method, compare parameter names, defaults, nullability and return types against PHPRedis stubs. Script this with `ReflectionMethod`.
2. Compare option constants (`OPT_*`, `REDIS_*`, `Redis::` aliases) against `ValkeyGlide::` constants.
3. Check `registerPHPRedisAliases()` covers `RedisArray` and `RedisSentinel` (not implemented here). Decide: out of scope, or separate plan.
4. Run phpredis's own test suite (`tests/RedisTest.php`) against `ValkeyGlide` aliases to catch behavior gaps.

## Phase 7: docs

1. Add a parity table to README (supported, deprecated, intentionally skipped).
2. CHANGELOG entry per phase.

## Out of scope unless you say otherwise

- `RedisArray`, `RedisSentinel` classes.
- phpredis-only session handler.

## Issues (rlunar/valkey-glide-php)

Phase 1: #39. Phase 2: #40. Phase 3: #41. Phase 4: #42. Phase 5: #43. Phase 6: #44. Phase 7: #45.

## Decisions

1. Redis-8-only commands (vector sets, likely `gcra`, `increx`, `digest`, `hgetWithMeta`, `msetex`): skip and document in the README.
2. `RedisArray` and `RedisSentinel`: out of scope.
3. One PR per phase.
