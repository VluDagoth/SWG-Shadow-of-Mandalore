#pragma once

struct lua_State;

// Internal screenplay persistence boundary, not a player command. Group world
// receipts and one participant's exact journal may be consumed in one BDB
// transaction. No GCW, faction, inventory or currency namespace is reused.
namespace VluAdventureJournal {
int read(lua_State* state);
int commit(lua_State* state);
int readUnderworld(lua_State* state);
int commitUnderworld(lua_State* state);
int guild(lua_State* state);
int paySmugglerInspection(lua_State* state);
}
