# Shadow of Mandalore

Server source for Shadow of Mandalore, a Star Wars Galaxies community server based on SWGEmu Core3. This snapshot reflects the deployed server and gameplay scripts on December 13, 2026.

## Explore the code

| Area | Location |
| --- | --- |
| C++ and IDL server implementation | [MMOCoreORB/src](MMOCoreORB/src) |
| Lua gameplay and content | [bin/scripts](MMOCoreORB/bin/scripts) |
| Quests, encounters and Galactic Journal | [Screenplays](MMOCoreORB/bin/scripts/screenplays) |
| Skills and professions | [Skills](MMOCoreORB/bin/scripts/skills) |
| Schema and reference data | [SQL](MMOCoreORB/sql) |
| Engine3 and IDL compiler | [Engine3](MMOCoreORB/utils/engine3) |
| Selected regression checks | [Tests](MMOCoreORB/tests) |

## Building on Linux

Use a case-sensitive filesystem. The build uses CMake, a C++ compiler, Java, Lua 5.3, MySQL or MariaDB development libraries, Berkeley DB, OpenSSL and zlib. The matching Engine3 sources and IDL compiler are included in the tree.

From the repository root, configure and build the server with the following commands.

```sh
cmake -S MMOCoreORB -B MMOCoreORB/build/local -DCMAKE_BUILD_TYPE=Release -DCOMPILE_TESTS=OFF -DRUN_GIT=OFF
cmake --build MMOCoreORB/build/local --target core3 --parallel 4
```

One standalone source check runs without a database or game installation.

```sh
python3 MMOCoreORB/tests/test_veteran_reward_milestone_guard.py
```

## Running a separate development galaxy

The working directory is `MMOCoreORB/bin`. Copy [config.lua.example](MMOCoreORB/bin/conf/config.lua.example) to `conf/config.lua` there. Supply the environment variables listed in the template and configure your own ordered TRE list, galaxy settings and local services. Keep credentials and local overrides outside Git.

**Use an empty, isolated database.** Review the SQL before importing it. The historical schema scripts contain table drops and reference data. Production databases, account records, custom game archives, client files, service configuration and deployment tools are excluded. Running the full custom world requires compatible game data beyond this source snapshot.

## Source and attribution

The snapshot combines Core3 revision `be575785a6c9`, Lua content revision `f699381190c2` and Engine3 revision `5e9458bf354c`. These identify the source inputs. Private development history is excluded. Publication changes include removing credential defaults, legacy issue tracker seed records, backup scripts and operator-specific tooling. Two holiday loot labels and six unreferenced filenames use Life Day names while retaining their registered identifiers. The sample configuration uses environment variables.

Built on [SWGEmu Core3](https://github.com/swgemu/Core3) and [Engine3](https://github.com/swgemu/engine3). See [COPYING](COPYING), [COPYING.LESSER](COPYING.LESSER) and the notices in individual files and third-party directories. The existing Windows workflows are separate from the server build.
