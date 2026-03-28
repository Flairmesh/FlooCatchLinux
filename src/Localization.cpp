#include "Localization.h"

#include <QHash>
#include <QLocale>
#include <QStringList>

namespace {

using StringTable = QHash<QString, QString>;

const QHash<QString, StringTable> &translations() {
    static const QHash<QString, StringTable> kTranslations = {
        { "en", {
            {"device_connected", "FlooGoo device connected"}, {"no_device_connected", "No FlooGoo device connected"},
            {"broadcasts", "Broadcasts"}, {"support", "Support"}, {"copyright", "Copyright © 2026 Flairmesh Technologies"},
            {"pin_required", "PIN Required"}, {"enter_pin_for_broadcast_format", "Enter the PIN for %1."}, {"this_broadcast", "this broadcast"},
            {"cancel", "Cancel"}, {"submit", "Submit"}, {"idle", "Idle"}, {"starting", "Starting"},
            {"on_device_format", "On %1"}, {"audio_failed_format", "Audio failed: %1"}, {"receiver_idle", "Idle"},
            {"receiver_scanning", "Scanning"}, {"receiver_syncing", "Syncing"}, {"receiver_streaming", "Streaming"},
            {"receiver_pin_required", "PIN Required"}, {"receiver_unknown", "Unknown"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "Expert Panel"}, {"query_sync", "Query Sync"}, {"start_scan", "Start Scan"},
            {"stop_scan", "Stop Scan"}, {"sync_selected", "Sync Selected"}, {"stop_sync", "Stop Sync"},
            {"session_log", "Session Log"}, {"receiver", "Receiver"}, {"audio", "Audio"},
            {"connected", "Connected"}, {"disconnected", "Disconnected"}, {"no_fma120_input", "No FMA120 input"},
            {"no_output_sink", "No output sink"}, {"audio_stopped", "Audio stopped"}
        } },
        { "zh-Hans", {
            {"device_connected", "FlooGoo 设备已连接"}, {"no_device_connected", "未连接 FlooGoo 设备"},
            {"broadcasts", "广播"}, {"support", "支持"}, {"copyright", "版权所有 © 2026 Flairmesh Technologies"},
            {"pin_required", "需要 PIN 码"}, {"enter_pin_for_broadcast_format", "请输入 %1 的 PIN 码。"}, {"this_broadcast", "此广播"},
            {"cancel", "取消"}, {"submit", "提交"}, {"idle", "空闲"}, {"starting", "启动中"},
            {"on_device_format", "在 %1 上"}, {"audio_failed_format", "音频失败：%1"}, {"receiver_idle", "空闲"},
            {"receiver_scanning", "扫描中"}, {"receiver_syncing", "同步中"}, {"receiver_streaming", "播放中"},
            {"receiver_pin_required", "需要 PIN 码"}, {"receiver_unknown", "未知"}, {"live", "直播"}, {"sync", "同步"},
            {"enc", "加密"}, {"expert_panel", "专家面板"}, {"query_sync", "查询同步"}, {"start_scan", "开始扫描"},
            {"stop_scan", "停止扫描"}, {"sync_selected", "同步所选"}, {"stop_sync", "停止同步"},
            {"session_log", "会话日志"}, {"receiver", "接收器"}, {"audio", "音频"},
            {"connected", "已连接"}, {"disconnected", "未连接"}, {"no_fma120_input", "未找到 FMA120 输入"},
            {"no_output_sink", "无输出设备"}, {"audio_stopped", "音频已停止"}
        } },
        { "zh-Hant", {
            {"device_connected", "FlooGoo 裝置已連接"}, {"no_device_connected", "未連接 FlooGoo 裝置"},
            {"broadcasts", "廣播"}, {"support", "支援"}, {"copyright", "版權所有 © 2026 Flairmesh Technologies"},
            {"pin_required", "需要 PIN 碼"}, {"enter_pin_for_broadcast_format", "請輸入 %1 的 PIN 碼。"}, {"this_broadcast", "此廣播"},
            {"cancel", "取消"}, {"submit", "提交"}, {"idle", "閒置"}, {"starting", "啟動中"},
            {"on_device_format", "在 %1 上"}, {"audio_failed_format", "音訊失敗：%1"}, {"receiver_idle", "閒置"},
            {"receiver_scanning", "掃描中"}, {"receiver_syncing", "同步中"}, {"receiver_streaming", "播放中"},
            {"receiver_pin_required", "需要 PIN 碼"}, {"receiver_unknown", "未知"}, {"live", "直播"}, {"sync", "同步"},
            {"enc", "加密"}, {"expert_panel", "專家面板"}, {"query_sync", "查詢同步"}, {"start_scan", "開始掃描"},
            {"stop_scan", "停止掃描"}, {"sync_selected", "同步所選"}, {"stop_sync", "停止同步"},
            {"session_log", "工作階段日誌"}, {"receiver", "接收器"}, {"audio", "音訊"},
            {"connected", "已連接"}, {"disconnected", "未連接"}, {"no_fma120_input", "找不到 FMA120 輸入"},
            {"no_output_sink", "沒有輸出裝置"}, {"audio_stopped", "音訊已停止"}
        } },
        { "ja", {
            {"device_connected", "FlooGoo デバイス接続済み"}, {"no_device_connected", "FlooGoo デバイス未接続"},
            {"broadcasts", "ブロードキャスト"}, {"support", "サポート"}, {"copyright", "著作権 © 2026 Flairmesh Technologies"},
            {"pin_required", "PIN が必要です"}, {"enter_pin_for_broadcast_format", "%1 の PIN を入力してください。"}, {"this_broadcast", "このブロードキャスト"},
            {"cancel", "キャンセル"}, {"submit", "送信"}, {"idle", "待機中"}, {"starting", "開始中"},
            {"on_device_format", "%1 で再生中"}, {"audio_failed_format", "音声エラー: %1"}, {"receiver_idle", "待機中"},
            {"receiver_scanning", "スキャン中"}, {"receiver_syncing", "同期中"}, {"receiver_streaming", "再生中"},
            {"receiver_pin_required", "PIN が必要です"}, {"receiver_unknown", "不明"}, {"live", "LIVE"}, {"sync", "同期"},
            {"enc", "暗号化"}, {"expert_panel", "詳細パネル"}, {"query_sync", "同期を確認"}, {"start_scan", "スキャン開始"},
            {"stop_scan", "スキャン停止"}, {"sync_selected", "選択を同期"}, {"stop_sync", "同期停止"},
            {"session_log", "セッションログ"}, {"receiver", "受信機"}, {"audio", "音声"},
            {"connected", "接続済み"}, {"disconnected", "未接続"}, {"no_fma120_input", "FMA120 入力がありません"},
            {"no_output_sink", "出力先がありません"}, {"audio_stopped", "音声停止"}
        } },
        { "ko", {
            {"device_connected", "FlooGoo 장치 연결됨"}, {"no_device_connected", "FlooGoo 장치가 연결되지 않음"},
            {"broadcasts", "방송"}, {"support", "지원"}, {"copyright", "저작권 © 2026 Flairmesh Technologies"},
            {"pin_required", "PIN 필요"}, {"enter_pin_for_broadcast_format", "%1의 PIN을 입력하세요."}, {"this_broadcast", "이 방송"},
            {"cancel", "취소"}, {"submit", "제출"}, {"idle", "대기"}, {"starting", "시작 중"},
            {"on_device_format", "%1에서 재생 중"}, {"audio_failed_format", "오디오 실패: %1"}, {"receiver_idle", "대기"},
            {"receiver_scanning", "검색 중"}, {"receiver_syncing", "동기화 중"}, {"receiver_streaming", "재생 중"},
            {"receiver_pin_required", "PIN 필요"}, {"receiver_unknown", "알 수 없음"}, {"live", "LIVE"}, {"sync", "동기화"},
            {"enc", "암호화"}, {"expert_panel", "전문가 패널"}, {"query_sync", "동기화 조회"}, {"start_scan", "검색 시작"},
            {"stop_scan", "검색 중지"}, {"sync_selected", "선택 항목 동기화"}, {"stop_sync", "동기화 중지"},
            {"session_log", "세션 로그"}, {"receiver", "수신기"}, {"audio", "오디오"},
            {"connected", "연결됨"}, {"disconnected", "연결 안 됨"}, {"no_fma120_input", "FMA120 입력 없음"},
            {"no_output_sink", "출력 장치 없음"}, {"audio_stopped", "오디오 중지됨"}
        } },
        { "fr", {
            {"device_connected", "Appareil FlooGoo connecté"}, {"no_device_connected", "Aucun appareil FlooGoo connecté"},
            {"broadcasts", "Diffusions"}, {"support", "Support"}, {"copyright", "Copyright © 2026 Flairmesh Technologies"},
            {"pin_required", "PIN requis"}, {"enter_pin_for_broadcast_format", "Saisissez le PIN pour %1."}, {"this_broadcast", "cette diffusion"},
            {"cancel", "Annuler"}, {"submit", "Valider"}, {"idle", "Inactif"}, {"starting", "Démarrage"},
            {"on_device_format", "Sur %1"}, {"audio_failed_format", "Échec audio : %1"}, {"receiver_idle", "Inactif"},
            {"receiver_scanning", "Recherche"}, {"receiver_syncing", "Synchronisation"}, {"receiver_streaming", "Lecture"},
            {"receiver_pin_required", "PIN requis"}, {"receiver_unknown", "Inconnu"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "Panneau expert"}, {"query_sync", "Interroger la synchro"}, {"start_scan", "Démarrer la recherche"},
            {"stop_scan", "Arrêter la recherche"}, {"sync_selected", "Synchroniser la sélection"}, {"stop_sync", "Arrêter la synchro"},
            {"session_log", "Journal de session"}, {"receiver", "Récepteur"}, {"audio", "Audio"},
            {"connected", "Connecté"}, {"disconnected", "Déconnecté"}, {"no_fma120_input", "Aucune entrée FMA120"},
            {"no_output_sink", "Aucune sortie audio"}, {"audio_stopped", "Audio arrêté"}
        } },
        { "de", {
            {"device_connected", "FlooGoo-Gerät verbunden"}, {"no_device_connected", "Kein FlooGoo-Gerät verbunden"},
            {"broadcasts", "Broadcasts"}, {"support", "Support"}, {"copyright", "Copyright © 2026 Flairmesh Technologies"},
            {"pin_required", "PIN erforderlich"}, {"enter_pin_for_broadcast_format", "PIN für %1 eingeben."}, {"this_broadcast", "diesen Broadcast"},
            {"cancel", "Abbrechen"}, {"submit", "Senden"}, {"idle", "Leerlauf"}, {"starting", "Startet"},
            {"on_device_format", "Auf %1"}, {"audio_failed_format", "Audiofehler: %1"}, {"receiver_idle", "Leerlauf"},
            {"receiver_scanning", "Suche läuft"}, {"receiver_syncing", "Synchronisierung"}, {"receiver_streaming", "Wiedergabe"},
            {"receiver_pin_required", "PIN erforderlich"}, {"receiver_unknown", "Unbekannt"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "Expertenbereich"}, {"query_sync", "Sync abfragen"}, {"start_scan", "Suche starten"},
            {"stop_scan", "Suche stoppen"}, {"sync_selected", "Auswahl synchronisieren"}, {"stop_sync", "Sync stoppen"},
            {"session_log", "Sitzungsprotokoll"}, {"receiver", "Empfänger"}, {"audio", "Audio"},
            {"connected", "Verbunden"}, {"disconnected", "Getrennt"}, {"no_fma120_input", "Kein FMA120-Eingang"},
            {"no_output_sink", "Kein Ausgabegerät"}, {"audio_stopped", "Audio gestoppt"}
        } },
        { "es", {
            {"device_connected", "Dispositivo FlooGoo conectado"}, {"no_device_connected", "Ningún dispositivo FlooGoo conectado"},
            {"broadcasts", "Emisiones"}, {"support", "Soporte"}, {"copyright", "Copyright © 2026 Flairmesh Technologies"},
            {"pin_required", "PIN requerido"}, {"enter_pin_for_broadcast_format", "Introduce el PIN de %1."}, {"this_broadcast", "esta emisión"},
            {"cancel", "Cancelar"}, {"submit", "Enviar"}, {"idle", "Inactivo"}, {"starting", "Iniciando"},
            {"on_device_format", "En %1"}, {"audio_failed_format", "Error de audio: %1"}, {"receiver_idle", "Inactivo"},
            {"receiver_scanning", "Buscando"}, {"receiver_syncing", "Sincronizando"}, {"receiver_streaming", "Reproduciendo"},
            {"receiver_pin_required", "PIN requerido"}, {"receiver_unknown", "Desconocido"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "Panel experto"}, {"query_sync", "Consultar sincronía"}, {"start_scan", "Iniciar búsqueda"},
            {"stop_scan", "Detener búsqueda"}, {"sync_selected", "Sincronizar selección"}, {"stop_sync", "Detener sincronía"},
            {"session_log", "Registro de sesión"}, {"receiver", "Receptor"}, {"audio", "Audio"},
            {"connected", "Conectado"}, {"disconnected", "Desconectado"}, {"no_fma120_input", "Sin entrada FMA120"},
            {"no_output_sink", "Sin salida de audio"}, {"audio_stopped", "Audio detenido"}
        } },
        { "pt-BR", {
            {"device_connected", "Dispositivo FlooGoo conectado"}, {"no_device_connected", "Nenhum dispositivo FlooGoo conectado"},
            {"broadcasts", "Transmissões"}, {"support", "Suporte"}, {"copyright", "Copyright © 2026 Flairmesh Technologies"},
            {"pin_required", "PIN necessário"}, {"enter_pin_for_broadcast_format", "Digite o PIN de %1."}, {"this_broadcast", "esta transmissão"},
            {"cancel", "Cancelar"}, {"submit", "Enviar"}, {"idle", "Inativo"}, {"starting", "Iniciando"},
            {"on_device_format", "Em %1"}, {"audio_failed_format", "Falha de áudio: %1"}, {"receiver_idle", "Inativo"},
            {"receiver_scanning", "Procurando"}, {"receiver_syncing", "Sincronizando"}, {"receiver_streaming", "Transmitindo"},
            {"receiver_pin_required", "PIN necessário"}, {"receiver_unknown", "Desconhecido"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "Painel avançado"}, {"query_sync", "Consultar sincronização"}, {"start_scan", "Iniciar busca"},
            {"stop_scan", "Parar busca"}, {"sync_selected", "Sincronizar selecionado"}, {"stop_sync", "Parar sincronização"},
            {"session_log", "Log da sessão"}, {"receiver", "Receptor"}, {"audio", "Áudio"},
            {"connected", "Conectado"}, {"disconnected", "Desconectado"}, {"no_fma120_input", "Sem entrada FMA120"},
            {"no_output_sink", "Sem saída de áudio"}, {"audio_stopped", "Áudio parado"}
        } },
        { "it", {
            {"device_connected", "Dispositivo FlooGoo connesso"}, {"no_device_connected", "Nessun dispositivo FlooGoo connesso"},
            {"broadcasts", "Trasmissioni"}, {"support", "Supporto"}, {"copyright", "Copyright © 2026 Flairmesh Technologies"},
            {"pin_required", "PIN richiesto"}, {"enter_pin_for_broadcast_format", "Inserisci il PIN per %1."}, {"this_broadcast", "questa trasmissione"},
            {"cancel", "Annulla"}, {"submit", "Invia"}, {"idle", "Inattivo"}, {"starting", "Avvio"},
            {"on_device_format", "Su %1"}, {"audio_failed_format", "Errore audio: %1"}, {"receiver_idle", "Inattivo"},
            {"receiver_scanning", "Scansione"}, {"receiver_syncing", "Sincronizzazione"}, {"receiver_streaming", "In riproduzione"},
            {"receiver_pin_required", "PIN richiesto"}, {"receiver_unknown", "Sconosciuto"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "Pannello esperto"}, {"query_sync", "Verifica sincronizzazione"}, {"start_scan", "Avvia scansione"},
            {"stop_scan", "Ferma scansione"}, {"sync_selected", "Sincronizza selezione"}, {"stop_sync", "Ferma sincronizzazione"},
            {"session_log", "Log sessione"}, {"receiver", "Ricevitore"}, {"audio", "Audio"},
            {"connected", "Connesso"}, {"disconnected", "Disconnesso"}, {"no_fma120_input", "Nessun ingresso FMA120"},
            {"no_output_sink", "Nessuna uscita audio"}, {"audio_stopped", "Audio fermo"}
        } },
        { "nl", {
            {"device_connected", "FlooGoo-apparaat verbonden"}, {"no_device_connected", "Geen FlooGoo-apparaat verbonden"},
            {"broadcasts", "Uitzendingen"}, {"support", "Ondersteuning"}, {"copyright", "Copyright © 2026 Flairmesh Technologies"},
            {"pin_required", "PIN vereist"}, {"enter_pin_for_broadcast_format", "Voer de PIN in voor %1."}, {"this_broadcast", "deze uitzending"},
            {"cancel", "Annuleren"}, {"submit", "Verzenden"}, {"idle", "Inactief"}, {"starting", "Starten"},
            {"on_device_format", "Op %1"}, {"audio_failed_format", "Audiofout: %1"}, {"receiver_idle", "Inactief"},
            {"receiver_scanning", "Scannen"}, {"receiver_syncing", "Synchroniseren"}, {"receiver_streaming", "Afspelen"},
            {"receiver_pin_required", "PIN vereist"}, {"receiver_unknown", "Onbekend"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "Expertpaneel"}, {"query_sync", "Synchronisatie opvragen"}, {"start_scan", "Scan starten"},
            {"stop_scan", "Scan stoppen"}, {"sync_selected", "Selectie synchroniseren"}, {"stop_sync", "Synchronisatie stoppen"},
            {"session_log", "Sessielogboek"}, {"receiver", "Ontvanger"}, {"audio", "Audio"},
            {"connected", "Verbonden"}, {"disconnected", "Niet verbonden"}, {"no_fma120_input", "Geen FMA120-invoer"},
            {"no_output_sink", "Geen audio-uitvoer"}, {"audio_stopped", "Audio gestopt"}
        } },
        { "ru", {
            {"device_connected", "Устройство FlooGoo подключено"}, {"no_device_connected", "Устройство FlooGoo не подключено"},
            {"broadcasts", "Трансляции"}, {"support", "Поддержка"}, {"copyright", "Авторские права © 2026 Flairmesh Technologies"},
            {"pin_required", "Требуется PIN"}, {"enter_pin_for_broadcast_format", "Введите PIN для %1."}, {"this_broadcast", "этой трансляции"},
            {"cancel", "Отмена"}, {"submit", "Отправить"}, {"idle", "Ожидание"}, {"starting", "Запуск"},
            {"on_device_format", "На %1"}, {"audio_failed_format", "Ошибка аудио: %1"}, {"receiver_idle", "Ожидание"},
            {"receiver_scanning", "Сканирование"}, {"receiver_syncing", "Синхронизация"}, {"receiver_streaming", "Воспроизведение"},
            {"receiver_pin_required", "Требуется PIN"}, {"receiver_unknown", "Неизвестно"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "Экспертная панель"}, {"query_sync", "Запросить синхронизацию"}, {"start_scan", "Начать поиск"},
            {"stop_scan", "Остановить поиск"}, {"sync_selected", "Синхронизировать выбранное"}, {"stop_sync", "Остановить синхронизацию"},
            {"session_log", "Журнал сеанса"}, {"receiver", "Приёмник"}, {"audio", "Аудио"},
            {"connected", "Подключено"}, {"disconnected", "Не подключено"}, {"no_fma120_input", "Нет входа FMA120"},
            {"no_output_sink", "Нет устройства вывода"}, {"audio_stopped", "Аудио остановлено"}
        } },
        { "hi", {
            {"device_connected", "FlooGoo डिवाइस जुड़ा हुआ है"}, {"no_device_connected", "कोई FlooGoo डिवाइस जुड़ी नहीं है"},
            {"broadcasts", "प्रसारण"}, {"support", "सहायता"}, {"copyright", "कॉपीराइट © 2026 Flairmesh Technologies"},
            {"pin_required", "PIN आवश्यक है"}, {"enter_pin_for_broadcast_format", "%1 के लिए PIN दर्ज करें।"}, {"this_broadcast", "इस प्रसारण"},
            {"cancel", "रद्द करें"}, {"submit", "जमा करें"}, {"idle", "निष्क्रिय"}, {"starting", "शुरू हो रहा है"},
            {"on_device_format", "%1 पर"}, {"audio_failed_format", "ऑडियो विफल: %1"}, {"receiver_idle", "निष्क्रिय"},
            {"receiver_scanning", "स्कैन हो रहा है"}, {"receiver_syncing", "सिंक हो रहा है"}, {"receiver_streaming", "स्ट्रीमिंग"},
            {"receiver_pin_required", "PIN आवश्यक है"}, {"receiver_unknown", "अज्ञात"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "विशेषज्ञ पैनल"}, {"query_sync", "सिंक जाँचें"}, {"start_scan", "स्कैन शुरू करें"},
            {"stop_scan", "स्कैन रोकें"}, {"sync_selected", "चयनित को सिंक करें"}, {"stop_sync", "सिंक रोकें"},
            {"session_log", "सत्र लॉग"}, {"receiver", "रिसीवर"}, {"audio", "ऑडियो"},
            {"connected", "जुड़ा हुआ"}, {"disconnected", "डिस्कनेक्टेड"}, {"no_fma120_input", "FMA120 इनपुट नहीं मिला"},
            {"no_output_sink", "कोई आउटपुट डिवाइस नहीं"}, {"audio_stopped", "ऑडियो बंद"}
        } },
        { "pl", {
            {"device_connected", "Urządzenie FlooGoo podłączone"}, {"no_device_connected", "Brak podłączonego urządzenia FlooGoo"},
            {"broadcasts", "Transmisje"}, {"support", "Pomoc"}, {"copyright", "Prawa autorskie © 2026 Flairmesh Technologies"},
            {"pin_required", "Wymagany PIN"}, {"enter_pin_for_broadcast_format", "Wprowadź PIN dla %1."}, {"this_broadcast", "tej transmisji"},
            {"cancel", "Anuluj"}, {"submit", "Wyślij"}, {"idle", "Bezczynny"}, {"starting", "Uruchamianie"},
            {"on_device_format", "Na %1"}, {"audio_failed_format", "Błąd audio: %1"}, {"receiver_idle", "Bezczynny"},
            {"receiver_scanning", "Skanowanie"}, {"receiver_syncing", "Synchronizacja"}, {"receiver_streaming", "Odtwarzanie"},
            {"receiver_pin_required", "Wymagany PIN"}, {"receiver_unknown", "Nieznany"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "Panel eksperta"}, {"query_sync", "Sprawdź synchronizację"}, {"start_scan", "Rozpocznij skanowanie"},
            {"stop_scan", "Zatrzymaj skanowanie"}, {"sync_selected", "Synchronizuj wybrane"}, {"stop_sync", "Zatrzymaj synchronizację"},
            {"session_log", "Dziennik sesji"}, {"receiver", "Odbiornik"}, {"audio", "Audio"},
            {"connected", "Podłączone"}, {"disconnected", "Odłączone"}, {"no_fma120_input", "Brak wejścia FMA120"},
            {"no_output_sink", "Brak wyjścia audio"}, {"audio_stopped", "Audio zatrzymane"}
        } },
        { "sk", {
            {"device_connected", "Zariadenie FlooGoo pripojené"}, {"no_device_connected", "Žiadne zariadenie FlooGoo nie je pripojené"},
            {"broadcasts", "Vysielania"}, {"support", "Podpora"}, {"copyright", "Autorské práva © 2026 Flairmesh Technologies"},
            {"pin_required", "Vyžaduje sa PIN"}, {"enter_pin_for_broadcast_format", "Zadajte PIN pre %1."}, {"this_broadcast", "toto vysielanie"},
            {"cancel", "Zrušiť"}, {"submit", "Odoslať"}, {"idle", "Nečinné"}, {"starting", "Spúšťa sa"},
            {"on_device_format", "Na %1"}, {"audio_failed_format", "Zlyhanie zvuku: %1"}, {"receiver_idle", "Nečinné"},
            {"receiver_scanning", "Skenovanie"}, {"receiver_syncing", "Synchronizácia"}, {"receiver_streaming", "Prehrávanie"},
            {"receiver_pin_required", "Vyžaduje sa PIN"}, {"receiver_unknown", "Neznáme"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "Expertný panel"}, {"query_sync", "Zistiť synchronizáciu"}, {"start_scan", "Spustiť skenovanie"},
            {"stop_scan", "Zastaviť skenovanie"}, {"sync_selected", "Synchronizovať vybrané"}, {"stop_sync", "Zastaviť synchronizáciu"},
            {"session_log", "Denník relácie"}, {"receiver", "Prijímač"}, {"audio", "Zvuk"},
            {"connected", "Pripojené"}, {"disconnected", "Odpojené"}, {"no_fma120_input", "Žiadny vstup FMA120"},
            {"no_output_sink", "Žiadne výstupné zariadenie"}, {"audio_stopped", "Zvuk zastavený"}
        } },
        { "sv", {
            {"device_connected", "FlooGoo-enhet ansluten"}, {"no_device_connected", "Ingen FlooGoo-enhet ansluten"},
            {"broadcasts", "Sändningar"}, {"support", "Support"}, {"copyright", "Copyright © 2026 Flairmesh Technologies"},
            {"pin_required", "PIN krävs"}, {"enter_pin_for_broadcast_format", "Ange PIN för %1."}, {"this_broadcast", "den här sändningen"},
            {"cancel", "Avbryt"}, {"submit", "Skicka"}, {"idle", "Vilande"}, {"starting", "Startar"},
            {"on_device_format", "På %1"}, {"audio_failed_format", "Ljudfel: %1"}, {"receiver_idle", "Vilande"},
            {"receiver_scanning", "Skannar"}, {"receiver_syncing", "Synkroniserar"}, {"receiver_streaming", "Spelar upp"},
            {"receiver_pin_required", "PIN krävs"}, {"receiver_unknown", "Okänd"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "Expertpanel"}, {"query_sync", "Fråga synk"}, {"start_scan", "Starta skanning"},
            {"stop_scan", "Stoppa skanning"}, {"sync_selected", "Synka vald"}, {"stop_sync", "Stoppa synk"},
            {"session_log", "Sessionslogg"}, {"receiver", "Mottagare"}, {"audio", "Ljud"},
            {"connected", "Ansluten"}, {"disconnected", "Frånkopplad"}, {"no_fma120_input", "Ingen FMA120-ingång"},
            {"no_output_sink", "Ingen ljudutgång"}, {"audio_stopped", "Ljud stoppat"}
        } },
        { "fi", {
            {"device_connected", "FlooGoo-laite yhdistetty"}, {"no_device_connected", "FlooGoo-laitetta ei ole yhdistetty"},
            {"broadcasts", "Lähetykset"}, {"support", "Tuki"}, {"copyright", "Tekijänoikeus © 2026 Flairmesh Technologies"},
            {"pin_required", "PIN vaaditaan"}, {"enter_pin_for_broadcast_format", "Anna PIN lähetykselle %1."}, {"this_broadcast", "tälle lähetykselle"},
            {"cancel", "Peruuta"}, {"submit", "Lähetä"}, {"idle", "Lepotila"}, {"starting", "Käynnistyy"},
            {"on_device_format", "Laitteessa %1"}, {"audio_failed_format", "Äänivirhe: %1"}, {"receiver_idle", "Lepotila"},
            {"receiver_scanning", "Etsitään"}, {"receiver_syncing", "Synkronoidaan"}, {"receiver_streaming", "Toistetaan"},
            {"receiver_pin_required", "PIN vaaditaan"}, {"receiver_unknown", "Tuntematon"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "Asiantuntijapaneeli"}, {"query_sync", "Kysy synkronointi"}, {"start_scan", "Aloita etsintä"},
            {"stop_scan", "Pysäytä etsintä"}, {"sync_selected", "Synkronoi valittu"}, {"stop_sync", "Pysäytä synkronointi"},
            {"session_log", "Istuntoloki"}, {"receiver", "Vastaanotin"}, {"audio", "Ääni"},
            {"connected", "Yhdistetty"}, {"disconnected", "Ei yhdistetty"}, {"no_fma120_input", "Ei FMA120-tuloa"},
            {"no_output_sink", "Ei äänilähtöä"}, {"audio_stopped", "Ääni pysäytetty"}
        } },
        { "nb", {
            {"device_connected", "FlooGoo-enhet tilkoblet"}, {"no_device_connected", "Ingen FlooGoo-enhet tilkoblet"},
            {"broadcasts", "Sendinger"}, {"support", "Støtte"}, {"copyright", "Opphavsrett © 2026 Flairmesh Technologies"},
            {"pin_required", "PIN kreves"}, {"enter_pin_for_broadcast_format", "Skriv inn PIN for %1."}, {"this_broadcast", "denne sendingen"},
            {"cancel", "Avbryt"}, {"submit", "Send"}, {"idle", "Inaktiv"}, {"starting", "Starter"},
            {"on_device_format", "På %1"}, {"audio_failed_format", "Lydfeil: %1"}, {"receiver_idle", "Inaktiv"},
            {"receiver_scanning", "Skanner"}, {"receiver_syncing", "Synkroniserer"}, {"receiver_streaming", "Spiller av"},
            {"receiver_pin_required", "PIN kreves"}, {"receiver_unknown", "Ukjent"}, {"live", "LIVE"}, {"sync", "SYNC"},
            {"enc", "ENC"}, {"expert_panel", "Ekspertpanel"}, {"query_sync", "Spør synk"}, {"start_scan", "Start skanning"},
            {"stop_scan", "Stopp skanning"}, {"sync_selected", "Synkroniser valgt"}, {"stop_sync", "Stopp synk"},
            {"session_log", "Øktlogg"}, {"receiver", "Mottaker"}, {"audio", "Lyd"},
            {"connected", "Tilkoblet"}, {"disconnected", "Frakoblet"}, {"no_fma120_input", "Ingen FMA120-inngang"},
            {"no_output_sink", "Ingen lydutgang"}, {"audio_stopped", "Lyd stoppet"}
        } }
    };
    return kTranslations;
}

QString normalizedLocale(const QString &localeName) {
    QString name = localeName;
    name.replace('_', '-');
    const int dot = name.indexOf('.');
    if (dot >= 0) {
        name = name.left(dot);
    }
    return name;
}

QString mapLocaleCandidate(const QString &candidate) {
    const auto &all = translations();
    const QString normalized = normalizedLocale(candidate);
    if (all.contains(normalized)) {
        return normalized;
    }
    if (normalized.startsWith("zh-Hans")) {
        return "zh-Hans";
    }
    if (normalized.startsWith("zh-Hant")) {
        return "zh-Hant";
    }
    if (normalized.startsWith("zh-CN") || normalized.startsWith("zh-SG")) {
        return "zh-Hans";
    }
    if (normalized.startsWith("zh-TW") || normalized.startsWith("zh-HK") || normalized.startsWith("zh-MO")) {
        return "zh-Hant";
    }
    if (normalized.startsWith("pt-BR")) {
        return "pt-BR";
    }
    const int dash = normalized.indexOf('-');
    const QString base = dash >= 0 ? normalized.left(dash) : normalized;
    if (base == "no" && all.contains("nb")) {
        return "nb";
    }
    if (all.contains(base)) {
        return base;
    }
    return QString();
}

QString currentLanguage() {
    const QStringList envVars = {"LC_ALL", "LC_MESSAGES", "LANGUAGE", "LANG"};
    for (const QString &envVar : envVars) {
        const QString raw = qEnvironmentVariable(envVar.toUtf8().constData()).trimmed();
        if (raw.isEmpty()) {
            continue;
        }
        const QStringList candidates = raw.split(':', Qt::SkipEmptyParts);
        for (const QString &candidate : candidates) {
            const QString mapped = mapLocaleCandidate(candidate.trimmed());
            if (!mapped.isEmpty()) {
                return mapped;
            }
        }
    }

    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &candidate : uiLanguages) {
        const QString mapped = mapLocaleCandidate(candidate);
        if (!mapped.isEmpty()) {
            return mapped;
        }
    }
    return "en";
}

QString translated(const QString &key) {
    const auto &all = translations();
    const QString lang = currentLanguage();
    const auto langIt = all.find(lang);
    if (langIt != all.end() && langIt->contains(key)) {
        return langIt->value(key);
    }
    return all.value("en").value(key, key);
}

}

namespace L10n {

QString t(const QString &key) {
    return translated(key);
}

QString f(const QString &key, const QString &argument) {
    return translated(key).arg(argument);
}

QString receiverState(ReceiverState state) {
    switch (state) {
    case ReceiverState::Idle: return t("receiver_idle");
    case ReceiverState::Scanning: return t("receiver_scanning");
    case ReceiverState::Syncing: return t("receiver_syncing");
    case ReceiverState::Streaming: return t("receiver_streaming");
    case ReceiverState::PinRequest: return t("receiver_pin_required");
    case ReceiverState::Unknown: return t("receiver_unknown");
    }
    return t("receiver_unknown");
}

QString audioStatus(const QString &status) {
    if (status == "Idle") {
        return t("idle");
    }
    if (status == "Starting") {
        return t("starting");
    }
    if (status == "No FMA120 input") {
        return t("no_fma120_input");
    }
    if (status == "No output sink") {
        return t("no_output_sink");
    }
    if (status == "Audio stopped") {
        return t("audio_stopped");
    }
    if (status == "Audio failed") {
        return t("audio_failed_format").arg(QString());
    }
    if (status.startsWith("On ")) {
        return f("on_device_format", status.mid(3));
    }
    if (status.startsWith("Audio failed: ")) {
        return f("audio_failed_format", status.mid(QString("Audio failed: ").size()));
    }
    return status;
}

}
