#pragma once

// Console Transfer → Send installed games. The sending console's web server
// offers chosen installed games as streamed NSPs (base, updates, DLC), built
// the same way the MTP Games drive builds them; nothing is written to the SD.
// The receiving console reads /games, then installs each file over HTTP.

#include "games_transfer_plan.hpp"
#include "mod_share.hpp"
#include "web_http.hpp"
#include <switch.h>
#include <string>
#include <vector>

namespace sphaira {

// the games the server offers. Holds title::Init() while non-empty.
// saves: the chosen saves of all games, packed already.
void WebGamesSetShared(std::vector<games_transfer::Pick> picks, const std::vector<games_transfer::PackedSave>& saves = {});
void WebGamesClear();
auto WebGamesIsSharing() -> bool;
// "mods":[...],"saves":[...] of one game. mod_files: each mod also has its "files" (the list on the USB cable).
auto GameExtrasJson(u64 app_id, const std::vector<mods::ShareMod>& mods, const std::vector<games_transfer::PackedSave>& saves, bool mod_files) -> std::string;

// GET /games: {"games":[{"id":"<16 hex>","name":"...","base":"...[BASE].nsp",
//   "files":[{"n":0,"name":"...nsp","size":N}],"mods":[{"name":"...","on":true}],
//   "saves":[{"name":"<user>","path":"/...zip","rel":"<place in the backup folder>.zip","size":N}]}]}
// The bytes of a save come from /download?path=.
void HandleGamesList(web::detail::Socket sock);
// GET /games/mods?id=<16 hex>&m=<index in "mods">: {"files":[{"path":"/...","rel":"contents/...","size":N}]}
// The bytes of a file come from /download?path=.
void HandleGameMod(web::detail::Socket sock, const std::string& query);
// GET /games/file?id=<16 hex>&n=<index>: the nsp bytes; honours Range (206).
void SendGameFile(web::detail::Socket sock, const std::string& req, const std::string& query);
// GET /games/share-update?id=<16 hex>: switches the sending console to ShareBridge for that game's update.
void HandleShareUpdate(web::detail::Socket sock, const std::string& query);

} // namespace sphaira
