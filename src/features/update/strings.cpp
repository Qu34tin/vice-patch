#include "strings.h"
#include <cwchar>

namespace {
using vp::update_feature::strings::Text;
struct Row { const wchar_t* prefix; Text text; };
// Keyed by the start of the locale name; the first match wins, so the specific zh variants come first.
const Text kHant = {L"有可用更新", L"全部更新", L"稍後", L"目前版本", L"最新版本", L"請重新啟動遊戲以完成。", L"未變更任何內容。請稍後再試。", L"關閉遊戲", L"繼續遊戲", L"在 GitHub 上加星號"};
const Row kRows[] = {
    {L"zh-TW", kHant},
    {L"zh-Hant", kHant},
    {L"zh-HK", kHant},
    {L"zh", {L"有可用更新", L"全部更新", L"稍后", L"当前版本", L"最新版本", L"请重新启动游戏以完成。", L"未做任何更改。请稍后重试。", L"关闭游戏", L"继续游戏", L"在 GitHub 上加星标"}},
    {L"pt", {L"Atualização disponível", L"Atualizar tudo", L"Depois", L"Versão atual", L"Versão mais recente", L"Reinicie o jogo para concluir.", L"Nada foi alterado. Tente novamente mais tarde.", L"Fechar o jogo", L"Continuar jogando", L"Estrelar no GitHub"}},
    {L"es", {L"Actualización disponible", L"Actualizar todo", L"Más tarde", L"Versión actual", L"Última versión", L"Reinicia el juego para terminar.", L"No se cambió nada. Inténtalo de nuevo más tarde.", L"Cerrar el juego", L"Seguir jugando", L"Dar estrella en GitHub"}},
    {L"fr", {L"Mise à jour disponible", L"Tout mettre à jour", L"Plus tard", L"Version actuelle", L"Dernière version", L"Redémarrez le jeu pour terminer.", L"Rien n'a été modifié. Réessayez plus tard.", L"Fermer le jeu", L"Continuer à jouer", L"Mettre une étoile sur GitHub"}},
    {L"de", {L"Update verfügbar", L"Alles aktualisieren", L"Später", L"Aktuelle Version", L"Neueste Version", L"Starte das Spiel neu, um abzuschließen.", L"Es wurde nichts geändert. Versuche es später erneut.", L"Spiel schließen", L"Weiterspielen", L"Auf GitHub mit Stern markieren"}},
    {L"it", {L"Aggiornamento disponibile", L"Aggiorna tutto", L"Più tardi", L"Versione attuale", L"Ultima versione", L"Riavvia il gioco per completare.", L"Non è stato modificato nulla. Riprova più tardi.", L"Chiudi il gioco", L"Continua a giocare", L"Metti una stella su GitHub"}},
    {L"pl", {L"Dostępna aktualizacja", L"Aktualizuj wszystko", L"Później", L"Obecna wersja", L"Najnowsza wersja", L"Uruchom grę ponownie, aby dokończyć.", L"Nic nie zostało zmienione. Spróbuj ponownie później.", L"Zamknij grę", L"Graj dalej", L"Daj gwiazdkę na GitHubie"}},
    {L"ru", {L"Доступно обновление", L"Обновить всё", L"Позже", L"Текущая версия", L"Последняя версия", L"Перезапустите игру, чтобы завершить.", L"Ничего не изменено. Повторите попытку позже.", L"Закрыть игру", L"Продолжить игру", L"Поставить звезду на GitHub"}},
    {L"tr", {L"Güncelleme mevcut", L"Tümünü güncelle", L"Sonra", L"Mevcut sürüm", L"En son sürüm", L"Tamamlamak için oyunu yeniden başlatın.", L"Hiçbir şey değiştirilmedi. Daha sonra tekrar deneyin.", L"Oyunu kapat", L"Oynamaya devam et", L"GitHub'da yıldızla"}},
    {L"ja", {L"アップデートがあります", L"すべて更新", L"あとで", L"現在のバージョン", L"最新バージョン", L"完了するにはゲームを再起動してください。", L"何も変更されていません。しばらくしてからもう一度お試しください。", L"ゲームを閉じる", L"プレイを続ける", L"GitHubでスターを付ける"}},
    {L"ko", {L"업데이트 가능", L"모두 업데이트", L"나중에", L"현재 버전", L"최신 버전", L"완료하려면 게임을 다시 시작하세요.", L"변경된 내용이 없습니다. 나중에 다시 시도하세요.", L"게임 닫기", L"계속 플레이", L"GitHub에서 별 표시"}},
};
const Text kEnglish = {L"Update available", L"Update all", L"Later", L"Current version", L"Latest version", L"Restart the game to finish.", L"Nothing was changed. Try again later.", L"Close game", L"Keep playing", L"Star on GitHub"};
}  // namespace

namespace vp::update_feature::strings {
namespace {
const Lang kLangs[] = {
    {L"en-US", L"English"}, {L"fr-FR", L"Français"}, {L"de-DE", L"Deutsch"}, {L"it-IT", L"Italiano"}, {L"es-ES", L"Español (España)"},
    {L"es-MX", L"Español (México)"}, {L"pt-BR", L"Português (Brasil)"}, {L"pt-PT", L"Português (Portugal)"}, {L"ru-RU", L"Русский"},
    {L"pl-PL", L"Polski"}, {L"ko-KR", L"한국어"}, {L"zh-CN", L"简体中文"}, {L"zh-TW", L"繁體中文"},
};
}  // namespace

int count() { return (int)(sizeof kLangs / sizeof kLangs[0]); }
const Lang& lang(int index) { return kLangs[index < 0 || index >= count() ? 0 : index]; }

int indexOf(const wchar_t* locale) {
    for (int i = 0; i < count(); i++) if (!_wcsicmp(locale, kLangs[i].code)) return i;
    if (!_wcsnicmp(locale, L"zh", 2)) return (wcsstr(locale, L"TW") || wcsstr(locale, L"HK") || wcsstr(locale, L"Hant")) ? 12 : 11;
    for (int i = 0; i < count(); i++)
        if (!_wcsnicmp(locale, kLangs[i].code, 2) && (!locale[2] || locale[2] == L'-' || locale[2] == L'_')) return i;
    return 0;
}

const Text& get(const wchar_t* locale) {
    for (const Row& r : kRows)
        if (!_wcsnicmp(locale, r.prefix, wcslen(r.prefix))) return r.text;
    return kEnglish;
}
}  // namespace vp::update_feature::strings
