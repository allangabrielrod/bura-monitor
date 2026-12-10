// Full-height screens: boot, offline and the first-run setup.
#include <stdio.h>
#include "screens.h"

static lv_obj_t *centered(lv_obj_t *parent, int gap) {
    lv_obj_t *c = column(parent, gap);
    lv_obj_set_width(c, lv_pct(100));
    grow(c);
    center(c);
    lv_obj_set_style_pad_all(c, 10, 0);
    return c;
}

// Side by side in landscape, stacked in portrait.
static lv_obj_t *split(lv_obj_t *parent, int gap) {
    lv_obj_t *c = box(parent, portrait() ? LV_FLEX_FLOW_COLUMN : LV_FLEX_FLOW_ROW, gap);
    lv_obj_set_width(c, lv_pct(100));
    grow(c);
    center(c);
    lv_obj_set_style_pad_all(c, portrait() ? 4 : 10, 0);
    return c;
}

static lv_obj_t *centeredText(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color, int width) {
    lv_obj_t *l = wrapLabel(parent, text, font, color, width);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    return l;
}

// Turns the loader icon, one spoke at a time.
static void spin(lv_obj_t *icon) {
    lv_obj_set_style_transform_pivot_x(icon, lv_pct(50), 0);
    lv_obj_set_style_transform_pivot_y(icon, lv_pct(50), 0);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, icon);
    lv_anim_set_values(&a, 0, 7);
    lv_anim_set_duration(&a, 900);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&a, [](void *o, int32_t step) { lv_obj_set_style_transform_rotation((lv_obj_t *)o, step * 450, 0); });
    lv_anim_start(&a);
}

// state: 0 pending, 1 in progress, 2 done
static void step(lv_obj_t *parent, const char *text, int state) {
    const Theme &T = theme();
    lv_obj_t *r = row(parent, 6);
    lv_obj_set_height(r, 18);
    lv_obj_t *icon = label(r, state == 2 ? ICON_CHECK : state == 1 ? ICON_LOADER : ICON_CIRCLE, &icons_12,
                           state == 2 ? T.up : state == 1 ? T.acc : T.t4);
    if (state == 1) spin(icon);
    label(r, text, state == 1 ? &font_700_12 : &font_500_12, state == 1 ? T.t1 : state == 2 ? T.t2 : T.t4);
}

static lv_obj_t *badge(lv_obj_t *parent, int size, const char *icon, const lv_font_t *font, uint32_t color) {
    lv_obj_t *b = row(parent);
    center(b);
    surface(b, theme().card, theme().line2, LV_RADIUS_CIRCLE);
    lv_obj_set_size(b, size, size);
    label(b, icon, font, color);
    return b;
}

static void boot(lv_obj_t *root) {
    const Theme &T = theme();
    lv_obj_t *s = split(root, 20);
    owl(s, 4, true);
    lv_obj_t *c = column(s, 8);
    lv_obj_set_width(c, 168);
    lv_obj_t *name = column(c, 2);
    label(name, "bura", &font_800_32, T.t1);
    label(name, tr().tag, &font_700_10, T.acc);
    static const int PCT[4] = {20, 40, 60, 80};
    progress(c, lv_pct(100), 4, PCT[ui.bootStage], T.acc, T.line);
    lv_obj_t *steps = column(c);
    step(steps, tx("Wi-Fi connected", "Wi-Fi conectado", "Wi-Fi conectado"), ui.bootStage > 0 ? 2 : 1);
    if (ui.bootStage > 0) step(steps, tx("Clock set", "Horário ajustado", "Hora ajustada"), ui.bootStage > 1 ? 2 : 1);
    if (ui.bootStage > 1) step(steps, tx("Fetching weather…", "Buscando o tempo…", "Buscando el tiempo…"), ui.bootStage > 2 ? 2 : 1);
    if (ui.bootStage > 2) step(steps, tx("Quotes and news…", "Cotações e notícias…", "Cotizaciones y noticias…"), 1);
    lv_obj_t *foot = column(c, 1);
    lv_obj_set_width(foot, lv_pct(100));
    char version[48];
    snprintf(version, sizeof version, "v1.0 · %s", settings.ssid);
    clampLabel(foot, version, &font_500_10, T.t4, 1);
    // The address lets a wrong city be fixed from the phone while this waits.
    if (ui.bootStage > 0) label(foot, plat::net().ip, &font_500_10, T.t4);
}

static void offline(lv_obj_t *root) {
    const Theme &T = theme();
    lv_obj_t *c = centered(root, 8);
    badge(c, 48, ICON_WIFI_OFF, &icons_22, T.down);
    label(c, tx("No internet", "Sem internet", "Sin internet"), &font_800_16, T.t1);
    centeredText(c, tx("Showing saved data. Trying again in 30 s.", "Mostrando dados salvos. Tentando de novo em 30 s.", "Mostrando datos guardados. Reintentando en 30 s."), &font_500_12, T.t3, 220);
    lv_obj_t *r = row(c, 6);
    button(r, tx("Try Now", "Tentar Agora", "Reintentar"), true, 32, [](lv_event_t *) { plat::retryConnect(); });
    button(r, tx("View Saved Data", "Ver Dados Salvos", "Ver Datos"), false, 32, goEvent, SCR_DASHBOARD);
}

static void setupLang(lv_obj_t *root) {
    const Theme &T = theme();
    lv_obj_t *c = centered(root, 10);
    lv_obj_t *brand = row(c, 8);
    owl(brand, 2, true);
    label(brand, "bura", &font_800_28, T.t1);
    centeredText(c, "Choose your language · Escolha o idioma", &font_500_12, T.t3, portrait() ? 200 : 300);
    lv_obj_t *list = column(c, 6);
    lv_obj_set_width(list, 220);
    static const int ORDER[3] = {1, 0, 2}; // English first
    for (int i : ORDER) {
        lv_obj_t *b = button(list, LANGS[i].name, false, 36, [](lv_event_t *e) {
            settings.lang = tapArg(e);
            plat::save();
            plat::startSetup();
        }, i);
        lv_obj_set_width(b, lv_pct(100));
        lv_obj_set_style_text_font(lv_obj_get_child(b, 0), &font_700_14, 0);
    }
}

static void setupBar(lv_obj_t *root, int position) {
    const Theme &T = theme();
    lv_obj_t *bar = row(root, 6);
    lv_obj_set_size(bar, lv_pct(100), 24);
    lv_obj_set_style_bg_color(bar, col(T.bar), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(bar, col(T.line), 0);
    lv_obj_set_style_border_width(bar, 1, 0);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_pad_hor(bar, 10, 0);
    owl(bar, 1, true);
    label(bar, "bura", &font_800_14, T.t1);
    grow(box(bar, LV_FLEX_FLOW_ROW));
    char pos[8];
    snprintf(pos, sizeof pos, "%d/4", position);
    label(bar, pos, &font_700_10, T.t4);
    lv_obj_t *dots = row(bar, 4);
    for (int k = 1; k <= 4; k++) dot(dots, k == position ? 14 : 6, 6, k <= position ? T.acc : T.line2);
}

static void setupJoin(lv_obj_t *root) {
    const Theme &T = theme();
    const NetInfo n = plat::net();
    lv_obj_t *s = split(root, portrait() ? 10 : 14);
    char qr[80];
    snprintf(qr, sizeof qr, "WIFI:T:WPA;S:%s;P:%s;;", n.apSsid, n.apPass);
    qrCode(s, qr, portrait() ? 96 : 112);
    lv_obj_t *c = column(s, 6);
    lv_obj_set_width(c, 168);
    label(c, tx("Connect your phone", "Conecte o celular", "Conecta el móvil"), &font_800_16, T.t1);
    wrapLabel(c, tx("Point your phone camera at the code. It joins the bura network by itself.", "Aponte a câmera do celular para o código. Ele entra na rede do bura sozinho.", "Apunta la cámara del móvil al código. Entra solo en la red de bura."), &font_500_12, T.t2, 168);
    lv_obj_t *info = card(c);
    lv_obj_set_width(info, lv_pct(100));
    lv_obj_set_style_pad_hor(info, 8, 0);
    lv_obj_set_style_pad_ver(info, 4, 0);
    auto line = [&](const char *key, const char *value) {
        lv_obj_t *r = row(info, 4);
        label(r, key, &font_500_10, T.t4);
        label(r, value, &font_700_12, T.t1);
    };
    line(tx("Network", "Rede", "Red"), n.apSsid);
    line(tx("Password", "Senha", "Clave"), n.apPass);
    if (!ui.reconf) return;
    lv_obj_t *keep = row(c, 6);
    lv_obj_set_width(keep, lv_pct(100));
    lv_obj_t *note = row(keep, 4);
    grow(note);
    label(note, ICON_SHIELD_CHECK, &icons_12, T.up);
    lv_obj_t *text = wrapLabel(note, tx("Your settings are still saved", "Seus ajustes continuam salvos", "Tus ajustes siguen guardados"), &font_700_10, T.up, 10);
    grow(text);
    button(keep, tx("Cancel", "Cancelar", "Cancelar"), false, 24, [](lv_event_t *) { plat::cancelSetup(); });
}

static void setupPhone(lv_obj_t *root) {
    const Theme &T = theme();
    lv_obj_t *s = split(root, portrait() ? 10 : 16);
    badge(s, 64, ICON_SMARTPHONE, &icons_32, T.acc);
    lv_obj_t *c = column(s, 6);
    lv_obj_set_width(c, 190);
    label(c, tx("Continue on phone", "Continue no celular", "Sigue en el móvil"), &font_800_16, T.t1);
    wrapLabel(c, tx("The setup page opened on your phone. If it did not, visit 192.168.4.1.", "A página de configuração abriu no celular. Se não abriu, acesse 192.168.4.1.", "La página se abrió en el móvil. Si no, entra en 192.168.4.1."), &font_500_12, T.t2, 190);
    lv_obj_t *steps = column(c);
    const char *const NAMES[4] = {tx("Home Wi-Fi", "Wi-Fi de casa", "Wi-Fi de casa"), tx("Stocks", "Ações", "Acciones"),
                                  tx("City", "Cidade", "Ciudad"), tx("Preferences", "Preferências", "Preferencias")};
    for (int i = 0; i < 4; i++) step(steps, NAMES[i], i < ui.portalStep ? 2 : i == ui.portalStep ? 1 : 0);
}

static void setupConnecting(lv_obj_t *root) {
    const Theme &T = theme();
    lv_obj_t *c = centered(root, 8);
    owl(c, portrait() ? 3 : 2, true);
    char title[64];
    snprintf(title, sizeof title, tx("Connecting to %s…", "Conectando a %s…", "Conectando a %s…"), settings.ssid);
    centeredText(c, title, &font_800_16, T.t1, lv_pct(100));
    progress(c, 180, 4, 45, T.acc, T.line);
    lv_obj_t *steps = column(c);
    step(steps, tx("Wi-Fi connected", "Wi-Fi conectado", "Wi-Fi conectado"), 1);
    step(steps, tx("Clock set", "Horário ajustado", "Hora ajustada"), 0);
    step(steps, tx("Quotes and news…", "Cotações e notícias…", "Cotizaciones y noticias…"), 0);
}

static void setupError(lv_obj_t *root) {
    const Theme &T = theme();
    lv_obj_t *c = centered(root, 8);
    badge(c, 44, ICON_WIFI_OFF, &icons_22, T.down);
    label(c, tx("Could not connect", "Não deu para conectar", "No se pudo conectar"), &font_800_16, T.t1);
    char text[180];
    snprintf(text, sizeof text,
             tx("The password for %s seems wrong. The bura network is still open: fix it on your phone.",
                "A senha da rede %s parece incorreta. A rede do bura continua aberta: corrija pelo celular.",
                "La clave de %s parece incorrecta. La red de bura sigue abierta: corrígela en el móvil."),
             settings.ssid);
    centeredText(c, text, &font_500_12, T.t3, portrait() ? 210 : 250);
    lv_obj_t *r = box(c, LV_FLEX_FLOW_ROW_WRAP, 6);
    lv_obj_set_width(r, lv_pct(100));
    center(r);
    button(r, tx("Try Again", "Tentar de Novo", "Reintentar"), true, 34, [](lv_event_t *) { plat::retryConnect(); });
    button(r, tx("Show Code", "Mostrar Código", "Ver Código"), false, 34, goEvent, SCR_SETUP_JOIN);
}

static void setupDone(lv_obj_t *root) {
    const Theme &T = theme();
    lv_obj_t *c = column(root, 8);
    lv_obj_set_width(c, lv_pct(100));
    grow(c);
    lv_obj_set_flex_align(c, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(c, 10, 0);

    lv_obj_t *head = row(c, 8);
    lv_obj_set_width(head, lv_pct(100));
    lv_obj_t *ok = row(head);
    center(ok);
    surface(ok, T.up, T.up, LV_RADIUS_CIRCLE);
    lv_obj_set_size(ok, 32, 32);
    label(ok, ICON_CHECK, &icons_16, T.onacc);
    lv_obj_t *title = column(head);
    grow(title);
    label(title, tx("All set", "Tudo pronto", "Todo listo"), &font_800_16, T.t1);
    wrapLabel(title, tx("You can change everything later in Settings.", "Você pode mudar tudo depois em Ajustes.", "Puedes cambiarlo todo en Ajustes."), &font_500_10, T.t4, lv_pct(100));

    lv_obj_t *grid = box(c, LV_FLEX_FLOW_ROW_WRAP, 4);
    lv_obj_set_width(grid, lv_pct(100));
    char stocks[24], themeCur[48];
    snprintf(stocks, sizeof stocks, tx("%d assets", "%d ativos", "%d activos"), followedCount());
    snprintf(themeCur, sizeof themeCur, "%s · %s", themeName(T), currencySymbol());
    const char *summary[4][3] = {{ICON_WIFI, "Wi-Fi", settings.ssid}, {ICON_TRENDING_UP, tx("Stocks", "Ações", "Acciones"), stocks},
                                 {ICON_MAP_PIN, tx("City", "Cidade", "Ciudad"), settings.city},
                                 {ICON_PALETTE, portrait() ? tr().theme : tx("Theme & currency", "Tema e moeda", "Tema y moneda"), themeCur}};
    const int cell = ((int)lv_display_get_horizontal_resolution(nullptr) - 24) / 2;
    for (auto &x : summary) {
        lv_obj_t *item = card(grid);
        lv_obj_set_width(item, cell);
        lv_obj_set_style_pad_hor(item, 8, 0);
        lv_obj_set_style_pad_ver(item, 4, 0);
        lv_obj_t *k = row(item, 4);
        lv_obj_set_width(k, lv_pct(100));
        label(k, x[0], &icons_10, T.t4);
        grow(clampLabel(k, x[1], &font_500_10, T.t4, 1));
        clampLabel(item, x[2], &font_700_12, T.t1, 1);
    }
    lv_obj_t *go = button(c, tx("Get Started", "Começar", "Empezar"), true, 36,
                            [](lv_event_t *) { plat::finishSetup(); });
    lv_obj_set_width(go, lv_pct(100));
    lv_obj_set_style_text_font(lv_obj_get_child(go, 0), &font_700_14, 0);
}

void buildSetup(lv_obj_t *root) {
    switch (ui.screen) {
    case SCR_BOOT: boot(root); break;
    case SCR_OFFLINE: offline(root); break;
    case SCR_SETUP_LANG: setupLang(root); break;
    case SCR_SETUP_JOIN: setupBar(root, 2); setupJoin(root); break;
    case SCR_SETUP_PHONE: setupBar(root, 3); setupPhone(root); break;
    case SCR_SETUP_CONNECTING: setupBar(root, 4); setupConnecting(root); break;
    case SCR_SETUP_ERROR: setupBar(root, 4); setupError(root); break;
    case SCR_SETUP_DONE: setupBar(root, 4); setupDone(root); break;
    default: break;
    }
}
