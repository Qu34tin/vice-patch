#include "strings.h"
#include <cwchar>

namespace {
using vp::exit_game::strings::Text;
struct Row { const wchar_t* prefix; Text text; };
// Keyed by the start of the locale name; the first match wins, so the specific zh variants come first.
const Row kRows[] = {
    {L"zh-TW", {L"離開遊戲", L"離開遊戲？", L"未儲存的進度將會遺失。", L"是", L"否", {L"地圖", L"遊戲", L"商店", L"說明", L"相片工作室", L"設定"}}},
    {L"zh-Hant", {L"離開遊戲", L"離開遊戲？", L"未儲存的進度將會遺失。", L"是", L"否", {L"地圖", L"遊戲", L"商店", L"說明", L"相片工作室", L"設定"}}},
    {L"zh-HK", {L"離開遊戲", L"離開遊戲？", L"未儲存的進度將會遺失。", L"是", L"否", {L"地圖", L"遊戲", L"商店", L"說明", L"相片工作室", L"設定"}}},
    {L"zh", {L"退出游戏", L"退出游戏？", L"未保存的进度将会丢失。", L"是", L"否", {L"地图", L"游戏", L"商店", L"帮助", L"照片工作室", L"设置"}}},
    {L"pt", {L"Sair do jogo", L"Sair do jogo?", L"Qualquer progresso não salvo será perdido.", L"Sim", L"Não", {L"Mapa", L"Jogo", L"Loja", L"Ajuda", L"Estúdio de fotos", L"Configurações"}}},
    {L"es", {L"Salir del juego", L"¿Salir del juego?", L"Se perderá el progreso que no hayas guardado.", L"Sí", L"No", {L"Mapa", L"Juego", L"Tienda", L"Ayuda", L"Estudio de fotos", L"Ajustes"}}},
    {L"fr", {L"Quitter le jeu", L"Quitter le jeu ?", L"Toute progression non sauvegardée sera perdue.", L"Oui", L"Non", {L"Carte", L"Jeu", L"Boutique", L"Aide", L"Studio photo", L"Paramètres"}}},
    {L"de", {L"Spiel beenden", L"Spiel beenden?", L"Nicht gespeicherter Fortschritt geht verloren.", L"Ja", L"Nein", {L"Karte", L"Spiel", L"Shop", L"Hilfe", L"Fotostudio", L"Einstellungen"}}},
    {L"it", {L"Esci dal gioco", L"Uscire dal gioco?", L"I progressi non salvati andranno persi.", L"Sì", L"No", {L"Mappa", L"Gioco", L"Negozio", L"Aiuto", L"Studio fotografico", L"Impostazioni"}}},
    {L"pl", {L"Wyjdź z gry", L"Wyjść z gry?", L"Niezapisany postęp zostanie utracony.", L"Tak", L"Nie", {L"Mapa", L"Gra", L"Sklep", L"Pomoc", L"Studio fotograficzne", L"Ustawienia"}}},
    {L"ru", {L"Выйти из игры", L"Выйти из игры?", L"Несохранённый прогресс будет потерян.", L"Да", L"Нет", {L"Карта", L"Игра", L"Магазин", L"Помощь", L"Фотостудия", L"Настройки"}}},
    {L"tr", {L"Oyundan çık", L"Oyundan çıkılsın mı?", L"Kaydedilmemiş ilerleme kaybolacak.", L"Evet", L"Hayır", {L"Harita", L"Oyun", L"Mağaza", L"Yardım", L"Fotoğraf stüdyosu", L"Ayarlar"}}},
    {L"ja", {L"ゲームを終了", L"ゲームを終了しますか？", L"保存していない進行状況は失われます。", L"はい", L"いいえ", {L"マップ", L"ゲーム", L"ストア", L"ヘルプ", L"フォトスタジオ", L"設定"}}},
    {L"ko", {L"게임 종료", L"게임을 종료하시겠습니까?", L"저장하지 않은 진행 상황은 사라집니다.", L"예", L"아니요", {L"지도", L"게임", L"상점", L"도움말", L"포토 스튜디오", L"설정"}}},
};
const Text kEnglish = {L"Exit game", L"Exit game?", L"Any progress you haven't saved will be lost.", L"Yes", L"No", {L"Map", L"Game", L"Store", L"Help", L"Photo Studio", L"Settings"}};
}  // namespace

namespace vp::exit_game::strings {
const Text& get(const wchar_t* locale) {
    for (const Row& r : kRows)
        if (!_wcsnicmp(locale, r.prefix, wcslen(r.prefix))) return r.text;
    return kEnglish;
}
}  // namespace vp::exit_game::strings
