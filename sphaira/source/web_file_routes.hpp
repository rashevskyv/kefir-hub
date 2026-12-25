#pragma once

#include "web_http.hpp"
#include <string>

namespace sphaira {

auto BuildFolderPage(std::string path_str) -> std::string;
// `attachment`: the browser saves the file; otherwise it shows it (picture, video).
void SendFile(web::detail::Socket sock, const std::string& req, const std::string& rel, bool attachment);
void HandleDelete(web::detail::Socket sock, const std::string& query);
void HandleListRecursive(web::detail::Socket sock, const std::string& query);
void HandleList(web::detail::Socket sock, const std::string& query);

} // namespace sphaira
