#pragma once
#include "theme_pack.hpp"
#include "theme_archive.hpp"
#include "http_fields.hpp"
#include "esp_http_server.h"
#include <cstdio>
#include <cstring>

namespace openosc::companion::web {
inline bool themePath(const char *uri, const char *path) {
    const auto length = std::strlen(path);
    return !std::strncmp(uri, path, length) && (!uri[length] || uri[length] == '?');
}
inline bool themeRoute(const char *uri) {
    return themePath(uri, "/themes") || themePath(uri, "/themes/preview") || themePath(uri, "/themes/json") || themePath(uri, "/themes/archive.js");
}
inline bool themeId(const char *uri, uint32_t &id) {
    const char *query = std::strchr(uri, '?');
    return query && number(query + 1, "id", id, 65535);
}
inline const themePack::Entry *findTheme(unsigned id) {
    for (const auto &theme : themePack::entries) if (theme.id == id) return &theme;
    return nullptr;
}
inline esp_err_t serveThemes(httpd_req_t *req) {
    if (themePath(req->uri, "/themes/archive.js")) {
        httpd_resp_set_type(req, "application/javascript; charset=utf-8");
        return httpd_resp_send(req, ThemeArchive, sizeof ThemeArchive - 1);
    }
    const bool json = themePath(req->uri, "/themes/json");
    if (json || themePath(req->uri, "/themes/preview")) {
        uint32_t id;
        const auto *theme = themeId(req->uri, id) ? findTheme(id) : nullptr;
        if (!theme) return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Unknown preview");
        if (json) {
            httpd_resp_set_type(req, "application/json");
            return httpd_resp_sendstr(req, theme->json);
        }
        httpd_resp_set_type(req, "image/jpeg");
        return httpd_resp_send(req, reinterpret_cast<const char *>(theme->preview), theme->size);
    }
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    if (httpd_resp_sendstr_chunk(req, R"html(<!doctype html><html lang="pl"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1"><title>Motywy ZOYI</title>
<style>
[hidden]{display:none!important}*{box-sizing:border-box}body{margin:0 auto;padding:24px;max-width:1160px;background:#10151e;color:#edf2fa;font:16px system-ui}
a{color:#8edbff}header{margin-bottom:24px}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,240px),1fr));gap:16px}
article{overflow:hidden;border:1px solid #42536a;border-radius:12px;background:#192331}img{width:100%;display:block}
h2,form{margin:12px}h2{font-size:1.1rem}button{padding:.65rem .9rem;background:#9bdcff;color:#10151e;border:0;border-radius:6px;cursor:pointer;font:inherit}
.actions{display:flex;flex-wrap:wrap;gap:8px}.secondary{background:#28394e;color:#edf2fa}
dialog{width:min(1000px,calc(100% - 24px));max-width:none;max-height:calc(100% - 24px);padding:16px;border:1px solid #536985;border-radius:12px;background:#192331;color:#edf2fa}
dialog::backdrop{background:#000b}.preview-head{display:flex;align-items:center;justify-content:space-between;gap:12px}
.preview-head h2,dialog form{margin:0}dialog p{margin:12px 0;color:#bdcce0}dialog img{object-fit:contain;max-height:65vh}
:focus-visible{outline:3px solid #fff;outline-offset:3px}
</style><header><a href="/">Ustawienia ESP32</a><h1>Motywy ekranu ZOYI</h1>
<form method="post" action="/themes/apply?id=0"><button>Przywróć motyw wbudowany</button></form>
<div class="actions"><label>Importuj ZIP <input type="file" id="pack-file" accept=".zip,application/zip"></label>
<button type="button" id="pack-export">Eksportuj ZIP</button></div>
<p>Import zastępuje poprzednią paczkę zapisaną w tej przeglądarce.</p>
<p id="pack-status" role="status"></p></header>)html") != ESP_OK) return ESP_FAIL;
    if (std::strstr(req->uri, "?saved=1") && httpd_resp_sendstr_chunk(req, "<p role=\"status\">Motyw zastosowany na mierniku.</p>") != ESP_OK)
        return ESP_FAIL;
    if (httpd_resp_sendstr_chunk(req, "<main class=\"grid\">") != ESP_OK) return ESP_FAIL;
    for (const auto &theme : themePack::entries) {
        char card[640];
        const int size = std::snprintf(card, sizeof card,
            "<article><img loading=\"lazy\" src=\"/themes/preview?id=%u\" alt=\"\"><h2>%s</h2>"
            "<form class=\"actions\" method=\"post\" action=\"/themes/apply?id=%u\">"
            "<button aria-label=\"Zastosuj %s\">Zastosuj</button>"
            "<button class=\"secondary\" type=\"button\" data-preview=\"%u\" aria-haspopup=\"dialog\">Podgląd</button></form></article>",
            theme.id, theme.name, theme.id, theme.name, theme.id);
        if (size < 0 || size >= int(sizeof card) || httpd_resp_send_chunk(req, card, size) != ESP_OK) return ESP_FAIL;
    }
    if (httpd_resp_sendstr_chunk(req, R"html(</main>
<section class="grid" id="imported-themes" aria-label="Zaimportowane motywy" hidden style="margin-top:16px"></section>
<dialog id="preview" aria-labelledby="preview-title" aria-describedby="preview-help">
<div class="preview-head"><h2 id="preview-title"></h2>
<form method="dialog"><button class="secondary" autofocus>Zamknij</button></form></div>
<p id="preview-help">Przykładowe widoki LCD: oscyloskop, multimetr i generator.</p>
<img alt="Podgląd kolorów motywu na ekranach ZOYI">
</dialog>
<script>
const preview = document.querySelector('#preview');
const previewImage = preview.querySelector('img');
let previewButton;
document.querySelector('.grid').addEventListener('click', event => {
  const button = event.target.closest('button[data-preview]');
  if (!button) return;
  openThemePreview(button, button.closest('article').querySelector('h2').textContent,
    '/themes/preview?id=' + button.dataset.preview);
});
function openThemePreview(button, title, source) {
  previewButton = button;
  preview.querySelector('h2').textContent = title;
  previewImage.src = source;
  preview.showModal();
}
preview.addEventListener('close', () => {
  previewImage.removeAttribute('src');
  previewButton.focus();
});
</script><script src="/themes/archive.js"></script></html>)html") != ESP_OK) return ESP_FAIL;
    return httpd_resp_sendstr_chunk(req, nullptr);
}
}
