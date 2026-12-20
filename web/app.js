(() => {
  "use strict";

  const I18N = {
    en: {
      workspace_label: "Workspace", close_drawer: "Close panel",
      issue_title: "Download needs attention", issue_copy: "Copy diagnostics",
      issue_403: "The site denied access. A yt-dlp update was requested in the background. Check the link and connection, then retry.",
      issue_format: "The requested format was unavailable. Try another resolution and check FFmpeg.",
      issue_ffmpeg: "FFmpeg could not complete processing. Check its location and available disk space.",
      issue_network: "The connection failed. Check your network and retry.",
      issue_extract: "Extraction failed. A yt-dlp update was requested in the background. Retry after it finishes.",
      issue_unknown: "The download failed. Copy the diagnostics to see the reported error.",
      platform_label: "Platform", platform_auto: "Detect automatically",
      update_ytdlp: "Check yt-dlp updates",
      update_ytdlp_note: "Royal dlp checks the official yt-dlp release automatically.",
      tiktok_ready: "TikTok · Combined audio and video preferred",
      tiktok_no_ffmpeg: "FFmpeg not found. Video downloads require a combined audio/video format.",
      tiktok_no_impersonation: "Chrome impersonation is unavailable in this yt-dlp build.",
      tiktok_impersonation: "Chrome impersonation available.",
      tiktok_403: "TikTok denied the request. Check your connection and update yt-dlp. Access may still be restricted.",
      tiktok_extract: "TikTok extraction failed. Try updating yt-dlp or checking the link.",
      ytdlp_update_ok: "yt-dlp update command completed.", ytdlp_update_fail: "yt-dlp update failed. See the console.",
      toast_missing_ffmpeg: "FFmpeg is required for MP3 conversion. Locate ffmpeg.exe first.",
      edition_badge: "ROYAL EDITION",
      auto_update: "Automatic updates", check_updates: "Check for updates", apply_update: "Restart and update",
      defer_update: "Later", update_ready: "Update ready", update_auto: "Restarts automatically when idle.",
      update_current: "You have the latest version.", update_error: "Update check failed.",
      update_unavailable: "Install Royal dlp using Setup to enable updates.",
      history_title: "Download history", history_desc: "Completed downloads and their source channels.",
      history_refresh: "Refresh", history_search: "Search history", history_channel: "Channel",
      history_date: "Downloaded", history_source: "Source", history_unknown: "Unknown",
      history_downloaded: "Downloaded from channel", history_listed: "Public videos and Shorts",
      brand_subtitle: "THE ULTIMATE MULTIMEDIA COMMANDER • C++20 & WEBVIEW2",
      refresh_tools_tip: "Re-scan yt-dlp & FFmpeg",
      lang_btn: "عربي",
      url_placeholder: "Enter YouTube, Playlist, Channel, or Media URL here...",
      paste: "PASTE",
      cookies_label: "COOKIES & SESSION",
      cookie_off: "Disabled",
      cookie_file: "cookies.txt",
      cookie_browser: "Browser",
      browse_cookies: "Browse cookies.txt",
      browser_name: "Browser:",
      mode_mp3_title: "AUDIO HIGH RES (MP3)",
      mode_mp3_desc: "Best audio converted via FFmpeg",
      mode_raw_title: "RAW AUDIO (ORIGINAL)",
      mode_raw_desc: "Zero re-encoding, pure stream",
      mode_video_title: "FULL VIDEO (HD / 4K)",
      mode_video_desc: "Best video + audio merged",
      mode_custom_title: "CUSTOM OPTIONS",
      mode_custom_desc: "Full manual flags & format probes",
      audio_format: "Output Format",
      audio_quality: "Audio Quality",
      q_best: "320 kbps / Best (VBR 0)",
      q_high: "High Quality (VBR 2)",
      q_med: "Balanced (VBR 5)",
      q_low: "Compact (VBR 8)",
      video_quality: "Resolution",
      vq_best: "Best Available (Max)",
      video_container: "Container",
      custom_flags_label: "Custom CLI Flags",
      opt_no_playlist: "Single Item (--no-playlist)",
      playlist_note: "YouTube playlist pages are downloaded into a folder per playlist automatically.",
      opt_channel: "Organize YouTube channels",
      channel_note: "Channel links download video into separate folders for videos, shorts and playlists. Live and archived streams are skipped.",
      channel_prepare: "Reading channel details…", channel_icon_failed: "Channel folder created without an icon.",
      channel_failed: "Could not prepare the channel.",
      input_mode: "Download source", input_single: "Single link", input_queue: "Download list",
      queue_label: "Links, one per line", queue_note: "Each link gets its own folder. Downloads run in order.",
      queue_invalid: "Enter valid HTTP or HTTPS links, one per line.", queue_item: "Download",
      queue_finished: "List finished", queue_failed: "Failed", queue_stopped: "List stopped",
      opt_write_thumb: "Also save thumbnail image",
      opt_embed_thumb: "Embed thumbnail in media",
      opt_embed_meta: "Embed Metadata",
      dest_label: "Destination",
      browse_folder: "Browse",
      open_folder: "Open Folder",
      cmd_preview_title: "LIVE ROYAL COMMAND PREVIEW",
      copy_cmd: "COPY",
      run_engine: "RUN DOWNLOAD ENGINE",
      running_engine: "ENGINE RUNNING...",
      abort_btn: "STOP / ABORT",
      stat_size: "SIZE",
      stat_speed: "SPEED",
      stat_eta: "ETA",
      console_title: "INTEGRATED ROYAL CONSOLE",
      auto_scroll: "Auto-scroll",
      clear_log: "Clear",
      phase_idle: "READY",
      phase_initializing: "INITIALIZING",
      phase_downloading: "DOWNLOADING",
      phase_extracting: "EXTRACTING AUDIO",
      phase_merging: "MERGING FFMPEG",
      phase_postprocessing: "POST-PROCESSING",
      phase_completed: "COMPLETED",
      phase_aborted: "ABORTED",
      phase_error: "ERROR",
      ytdlp_online: "ONLINE",
      ytdlp_missing: "MISSING (CLICK)",
      ffmpeg_ready: "READY",
      ffmpeg_missing: "MISSING (CLICK)",
      cookie_none: "No file selected",
      cookie_missing: "File not found",
      cookie_invalid: "Empty or invalid format",
      cookie_active: "ACTIVE",
      toast_copied: "Command copied to clipboard",
      toast_missing_url: "Please enter a valid video or audio URL first",
      toast_missing_ytdlp: "yt-dlp.exe not found — click the red yt-dlp badge to locate it",
      toast_already_running: "A download process is already running",
      toast_done: "Download completed successfully!",
      toast_aborted: "Download aborted",
      toast_error: "Process finished with an error. Check console log.",
      item_prefix: "Item",
      lib_title: "Folder library", lib_desc: "Inspect media and interrupted transfers in the selected folder.",
      lib_scan: "Scan folder", lib_session: "Last download", lib_resume: "Resume download",
      lib_search: "Search files", lib_sort_name: "Name", lib_sort_height: "Resolution", lib_sort_size: "Size",
      lib_name: "File", lib_format: "Format", lib_quality: "Quality", lib_size: "Size", lib_state: "Status",
      lib_scanning: "Scanning folder…", lib_empty: "No media found", lib_done: "Scan complete",
      lib_error: "Folder could not be scanned", lib_partial: "Partial", lib_complete: "File",
      lib_unknown: "Unknown", lib_no_probe: "Install ffprobe alongside FFmpeg for quality details.",
      lib_limited: "Scan limit reached", lib_interrupted: "Interrupted", lib_running: "Running",
      lib_completed: "Completed", lib_progress: "Last stream progress", lib_showing: "Showing first"
    },
    ar: {
      workspace_label: "مساحة العمل", close_drawer: "إغلاق اللوحة",
      issue_title: "التحميل يحتاج مراجعة", issue_copy: "نسخ تفاصيل الخطأ",
      issue_403: "الموقع رفض الوصول. طلبنا فحص تحديث yt-dlp في الخلفية. راجع الرابط والاتصال ثم أعد المحاولة.",
      issue_format: "الصيغة المطلوبة غير متاحة. جرّب دقة أخرى وتحقق من FFmpeg.",
      issue_ffmpeg: "تعذرت معالجة الملف بواسطة FFmpeg. راجع مساره والمساحة المتاحة.",
      issue_network: "فشل الاتصال. راجع الشبكة ثم أعد المحاولة.",
      issue_extract: "تعذر استخراج الفيديو. طلبنا فحص تحديث yt-dlp في الخلفية. أعد المحاولة بعد اكتماله.",
      issue_unknown: "فشل التنزيل. انسخ تفاصيل الخطأ للاطلاع على الرسالة.",
      platform_label: "المنصة", platform_auto: "اكتشاف تلقائي",
      update_ytdlp: "فحص تحديثات yt-dlp",
      update_ytdlp_note: "تفحص Royal dlp الإصدار الرسمي من yt-dlp تلقائيًا.",
      tiktok_ready: "تيك توك · تفضيل فيديو مدمج بالصوت",
      tiktok_no_ffmpeg: "FFmpeg غير موجود. يلزم توفر صيغة فيديو مدمجة بالصوت.",
      tiktok_no_impersonation: "نسخة yt-dlp الحالية لا توفر محاكاة Chrome.",
      tiktok_impersonation: "محاكاة Chrome متاحة.",
      tiktok_403: "تيك توك رفض الطلب. راجع الاتصال وحدّث yt-dlp. قد يظل الوصول مقيدًا.",
      tiktok_extract: "تعذر استخراج الفيديو من تيك توك. حدّث yt-dlp أو راجع الرابط.",
      ytdlp_update_ok: "اكتمل أمر تحديث yt-dlp.", ytdlp_update_fail: "فشل تحديث yt-dlp. راجع سجل الكونسول.",
      toast_missing_ffmpeg: "تحويل MP3 يحتاج FFmpeg. حدد ملف ffmpeg.exe أولاً.",
      edition_badge: "الإصدار الملكي",
      auto_update: "التحديث التلقائي", check_updates: "فحص التحديثات", apply_update: "إعادة التشغيل والتحديث",
      defer_update: "لاحقاً", update_ready: "التحديث جاهز", update_auto: "سيُعاد التشغيل تلقائياً عند خلو الأداة.",
      update_current: "لديك أحدث إصدار.", update_error: "تعذر فحص التحديثات.",
      update_unavailable: "ثبّت الأداة باستخدام المثبت لتفعيل التحديثات.",
      history_title: "سجل التحميلات", history_desc: "التحميلات المكتملة والقنوات التي جاءت منها.",
      history_refresh: "تحديث", history_search: "ابحث في السجل", history_channel: "القناة",
      history_date: "تاريخ التحميل", history_source: "المصدر", history_unknown: "غير معروف",
      history_downloaded: "تم تنزيله من القناة", history_listed: "الفيديوهات والشورتز العامة",
      brand_subtitle: "القائد الملكي للوسائط المتعددة • محرك C++20 و WebView2",
      refresh_tools_tip: "إعادة فحص yt-dlp و FFmpeg",
      lang_btn: "EN",
      url_placeholder: "أدخل رابط الفيديو أو القائمة أو الصوت هنا...",
      paste: "لصق سريع",
      cookies_label: "الكوكيز والجلسة",
      cookie_off: "معطل",
      cookie_file: "ملف cookies.txt",
      cookie_browser: "جلسة المتصفح",
      browse_cookies: "اختيار cookies.txt",
      browser_name: "المتصفح:",
      mode_mp3_title: "صوت فائق الدقة (MP3)",
      mode_mp3_desc: "أعلى جودة صوت عبر FFmpeg",
      mode_raw_title: "صوت خام أصلي",
      mode_raw_desc: "بدون إعادة ترميز (البث الأصلي)",
      mode_video_title: "فيديو كامل (HD / 4K)",
      mode_video_desc: "أفضل فيديو + صوت مدمجين",
      mode_custom_title: "خيارات مخصصة",
      mode_custom_desc: "تحكم كامل بأوامر yt-dlp اليدوية",
      audio_format: "صيغة الصوت",
      audio_quality: "جودة الصوت",
      q_best: "أعلى جودة 320 kbps (VBR 0)",
      q_high: "جودة عالية (VBR 2)",
      q_med: "جودة متوازنة (VBR 5)",
      q_low: "حجم مضغوط (VBR 8)",
      video_quality: "الدقة المطلوبة",
      vq_best: "أعلى دقة متاحة",
      video_container: "الحاوية",
      custom_flags_label: "أوامر إضافية (CLI Flags)",
      opt_no_playlist: "عنصر واحد فقط (--no-playlist)",
      playlist_note: "روابط صفحة قوائم YouTube تُحفظ تلقائياً في مجلد مستقل لكل قائمة.",
      opt_channel: "تنظيم قنوات YouTube",
      channel_note: "روابط القنوات تُنزّل الفيديو بجودة الفيديو المحددة، وتفصل الفيديوهات والشورتز والقوائم. يتم تخطي البث المباشر وتسجيلاته.",
      channel_prepare: "جارٍ قراءة بيانات القناة…", channel_icon_failed: "تم إنشاء مجلد القناة دون أيقونة.",
      channel_failed: "تعذر تجهيز القناة.",
      input_mode: "مصدر التنزيل", input_single: "رابط واحد", input_queue: "قائمة تنزيل",
      queue_label: "الروابط، رابط في كل سطر", queue_note: "لكل رابط مجلد مستقل. يبدأ التنزيل بالترتيب.",
      queue_invalid: "أدخل روابط HTTP أو HTTPS صالحة، رابطاً في كل سطر.", queue_item: "تنزيل",
      queue_finished: "انتهت القائمة", queue_failed: "فشل", queue_stopped: "توقفت القائمة",
      opt_write_thumb: "حفظ نسخة منفصلة من الصورة المصغّرة",
      opt_embed_thumb: "تضمين الصورة المصغّرة داخل الملف",
      opt_embed_meta: "دمج البيانات الوصفية",
      dest_label: "مجلد الحفظ",
      browse_folder: "استعراض",
      open_folder: "فتح المجلد",
      cmd_preview_title: "معاينة الأمر الملكي اللحظية",
      copy_cmd: "نسخ",
      run_engine: "تشغيل محرك التحميل",
      running_engine: "المحرك قيد التشغيل...",
      abort_btn: "إيقاف فوري",
      stat_size: "الحجم",
      stat_speed: "السرعة",
      stat_eta: "المتبقي",
      console_title: "صندوق الكونسول الملكي المباشر",
      auto_scroll: "تمرير تلقائي",
      clear_log: "مسح",
      phase_idle: "جاهز",
      phase_initializing: "جاري التهيئة",
      phase_downloading: "جاري التحميل",
      phase_extracting: "استخراج الصوت",
      phase_merging: "دمج عبر FFmpeg",
      phase_postprocessing: "معالجة نهائية",
      phase_completed: "اكتمل التحميل",
      phase_aborted: "تم الإيقاف",
      phase_error: "خطأ",
      ytdlp_online: "متصل",
      ytdlp_missing: "غير موجود (اضغط للتحديد)",
      ffmpeg_ready: "جاهز",
      ffmpeg_missing: "غير موجود (اضغط للتحديد)",
      cookie_none: "لم يتم اختيار ملف",
      cookie_missing: "الملف غير موجود",
      cookie_invalid: "ملف فارغ أو غير صالح",
      cookie_active: "نشط",
      toast_copied: "تم نسخ الأمر إلى الحافظة",
      toast_missing_url: "يرجى إدخال رابط فيديو أو صوت أولاً",
      toast_missing_ytdlp: "ملف yt-dlp.exe غير موجود — اضغط على المؤشر الأحمر لتحديده",
      toast_already_running: "يوجد عملية تحميل قيد التشغيل بالفعل",
      toast_done: "تم التحميل بنجاح!",
      toast_aborted: "تم إيقاف عملية التحميل",
      toast_error: "انتهت العملية بوجود خطأ. راجع سجل الكونسول.",
      item_prefix: "ملف",
      lib_title: "مكتبة المجلد", lib_desc: "فحص الوسائط وعمليات التحميل المتوقفة في المجلد المحدد.",
      lib_scan: "فحص المجلد", lib_session: "آخر تحميل", lib_resume: "استكمال التحميل",
      lib_search: "ابحث في الملفات", lib_sort_name: "الاسم", lib_sort_height: "الدقة", lib_sort_size: "الحجم",
      lib_name: "الملف", lib_format: "الصيغة", lib_quality: "الجودة", lib_size: "الحجم", lib_state: "الحالة",
      lib_scanning: "جاري فحص المجلد…", lib_empty: "لم يتم العثور على وسائط", lib_done: "اكتمل الفحص",
      lib_error: "تعذر فحص المجلد", lib_partial: "غير مكتمل", lib_complete: "ملف",
      lib_unknown: "غير معروف", lib_no_probe: "ضع ffprobe بجوار FFmpeg لعرض تفاصيل الجودة.",
      lib_limited: "تم بلوغ حد الفحص", lib_interrupted: "متوقف", lib_running: "قيد التشغيل",
      lib_completed: "مكتمل", lib_progress: "تقدم آخر بث", lib_showing: "عرض أول"
    }
  };

  const state = {
    lang: "en",
    config: {
      lang: "en",
      platform: "auto",
      ytdlpPath: "",
      ffmpegPath: "",
      outputDir: "",
      cookiesFile: "",
      cookieSource: "none",
      cookieBrowser: "chrome",
      mode: "audio_mp3",
      audioFormat: "mp3",
      audioQuality: "0",
      videoQuality: "1080",
      videoContainer: "mp4",
      outputTemplate: "%(title)s.%(ext)s",
      customFlags: "",
      noPlaylist: true,
      writeThumbnail: false,
      embedThumbnail: true,
      embedMetadata: false,
      queueMode: false,
      queueText: "",
      organizeChannel: true,
      autoUpdate: true
    },
    tools: {},
    cookies: {},
    running: false,
    phase: "idle",
    activeProgressLineEl: null,
    library: { scanId: null, items: [], session: null, hasProbe: false, scanning: false, error: false, limited: false },
    queue: null,
    channel: null,
    history: { items: [], channels: [] },
    updateVersion: "",
    updateDeferred: false,
    toolUpdating: false, tiktokHintShown: false, drawer: null, drawerTrigger: null, errors: []
  };

  const $ = (id) => document.getElementById(id);
  let updateTimer = null;

  function postBridge(payload) {
    if (window.chrome && window.chrome.webview) {
      window.chrome.webview.postMessage(payload);
    }
  }

  function t(key) {
    return (I18N[state.lang] && I18N[state.lang][key]) || I18N.en[key] || key;
  }

  function applyLanguage(lang) {
    state.lang = lang === "ar" ? "ar" : "en";
    state.config.lang = state.lang;
    document.documentElement.lang = state.lang;
    document.documentElement.dir = state.lang === "ar" ? "rtl" : "ltr";

    $("langLabel").textContent = t("lang_btn");

    document.querySelectorAll("[data-i18n]").forEach((el) => {
      const k = el.getAttribute("data-i18n");
      if (k) el.textContent = t(k);
    });
    document.querySelectorAll("[data-i18n-placeholder]").forEach((el) => {
      const k = el.getAttribute("data-i18n-placeholder");
      if (k) el.setAttribute("placeholder", t(k));
    });
    document.querySelectorAll("[data-i18n-title]").forEach((el) => {
      const k = el.getAttribute("data-i18n-title");
      if (k) el.setAttribute("title", t(k));
    });

    $("downloadBtnText").textContent = state.running ? t("running_engine") : t("run_engine");
    updatePhaseUI(state.phase);
    renderToolsStatus();
    renderCookieStatus();
    renderHistory();
    scheduleUpdate();
  }

  function showToast(message, level = "info") {
    const box = $("toastContainer");
    const div = document.createElement("div");
    div.className = `toast toast-${level}`;
    div.textContent = message;
    box.appendChild(div);
    setTimeout(() => {
      div.style.opacity = "0";
      div.style.transform = "translateY(6px)";
      div.style.transition = "all 0.2s ease";
      setTimeout(() => div.remove(), 220);
    }, 3000);
  }

  function appendConsoleLine(text, level = "info", replaceProgress = false) {
    const out = $("consoleOutput");
    if (replaceProgress && state.activeProgressLineEl && state.activeProgressLineEl.parentNode === out) {
      state.activeProgressLineEl.textContent = text;
      state.activeProgressLineEl.className = `log-line log-${level}`;
    } else {
      const div = document.createElement("div");
      div.className = `log-line log-${level}`;
      div.textContent = text;
      out.appendChild(div);
      state.activeProgressLineEl = replaceProgress ? div : null;

      while (out.childElementCount > 1200) {
        out.removeChild(out.firstElementChild);
      }
    }
    if ($("chkAutoScroll").checked) {
      out.scrollTop = out.scrollHeight;
    }
  }

  function updatePhaseUI(phase) {
    state.phase = phase || "idle";
    const badge = $("phaseBadge");
    const mapKey = `phase_${state.phase}`;
    badge.textContent = t(mapKey);

    badge.className = "phase-pill";
    if (state.phase === "completed") badge.classList.add("phase-done");
    else if (state.phase === "error" || state.phase === "aborted") badge.classList.add("phase-err");
    else if (state.phase === "extracting" || state.phase === "merging" || state.phase === "postprocessing") badge.classList.add("phase-post");
    else if (state.phase === "downloading" || state.phase === "initializing") badge.classList.add("phase-active");
    else badge.classList.add("phase-idle");
  }

  function setProgressUI(p) {
    const pct = typeof p.percent === "number" && p.percent >= 0 ? Math.min(100, Math.max(0, p.percent)) : 0;
    const pctStr = pct.toFixed(pct === 100 || pct === 0 ? 0 : 1) + "%";
    $("progressFill").style.width = `${pct}%`;
    $("ringPercent").textContent = `${Math.round(pct)}%`;

    const circ = 113.1;
    $("ringFill").style.strokeDashoffset = (circ - (circ * pct) / 100).toFixed(2);
    $("ringFill").style.stroke = p.phase === "completed" ? "var(--emerald)" : (p.phase === "error" ? "var(--ruby)" : "var(--gold-bright)");

    $("statSize").textContent = p.size || "--";
    $("statSpeed").textContent = p.speed || "--";
    $("statEta").textContent = p.eta || "--";

    if (p.itemTotal > 0 && p.itemIndex > 0) {
      $("playlistItemBadge").classList.remove("hidden");
      $("playlistItemBadge").textContent = `${t("item_prefix")} ${p.itemIndex} / ${p.itemTotal}`;
    } else {
      $("playlistItemBadge").classList.add("hidden");
    }

    if (p.phase) updatePhaseUI(p.phase);
  }

  function updateMaxIcon(isMax) {
    const btn = $("btnMax");
    if (!btn) return;
    btn.innerHTML = isMax
      ? '<svg viewBox="0 0 12 12"><rect x="2" y="4" width="6" height="6" fill="none" stroke="currentColor" stroke-width="1.2"/><polyline points="4,4 4,2 10,2 10,8 8,8" fill="none" stroke="currentColor" stroke-width="1.2"/></svg>'
      : '<svg viewBox="0 0 12 12"><rect x="2.5" y="2.5" width="7" height="7" fill="none" stroke="currentColor" stroke-width="1.3"/></svg>';
  }

  function setRunningState(running) {
    state.running = running;
    if (running) {
      state.tiktokHintShown = false;
      state.errors = [];
      $("downloadIssue").hidden = true;
    }
    $("platformSelect").disabled = running;
    $("btnUpdateYtdlp").disabled = state.toolUpdating;
    const btnDl = $("btnDownload");
    const btnAb = $("btnAbort");
    btnDl.disabled = running;
    btnDl.classList.toggle("running", running);
    btnAb.disabled = !running;
    $("downloadBtnText").textContent = running ? t("running_engine") : t("run_engine");
    $("inputMode").disabled = running;
    $("queueInput").disabled = running;
    $("btnPasteQueue").disabled = running;
    scheduleUpdate();
  }

  function renderToolsStatus() {
    const pYt = $("pillYtdlp");
    const pFf = $("pillFfmpeg");

    if (state.tools.ytdlpFound) {
      pYt.className = "status-pill status-ok";
      $("ytdlpStatusText").textContent = state.tools.ytdlpVersion
        ? `${t("ytdlp_online")} (${state.tools.ytdlpVersion})`
        : t("ytdlp_online");
      pYt.title = state.tools.ytdlpPath || "";
    } else {
      pYt.className = "status-pill status-err";
      $("ytdlpStatusText").textContent = t("ytdlp_missing");
    }

    if (state.tools.ffmpegFound) {
      pFf.className = "status-pill status-ok";
      $("ffmpegStatusText").textContent = state.tools.ffmpegVersion
        ? `${t("ffmpeg_ready")} (${state.tools.ffmpegVersion})`
        : t("ffmpeg_ready");
      pFf.title = state.tools.ffmpegPath || "";
    } else {
      pFf.className = "status-pill status-err";
      $("ffmpegStatusText").textContent = t("ffmpeg_missing");
    }
  }

  function renderCookieStatus() {
    const src = state.config.cookieSource || "none";
    document.querySelectorAll(".seg-btn[data-cookie]").forEach((btn) => {
      btn.classList.toggle("active", btn.dataset.cookie === src);
    });

    $("cookieFileControls").classList.toggle("hidden", src !== "file");
    $("cookieBrowserControls").classList.toggle("hidden", src !== "browser");

    const badge = $("cookieBadge");
    const txt = $("cookieBadgeText");
    const pathChip = $("cookieFileName");
    const cs = state.cookies || {};

    if (!state.config.cookiesFile) {
      badge.className = "cookie-status-badge badge-neutral";
      txt.textContent = t("cookie_none");
      pathChip.textContent = "";
    } else if (!cs.exists) {
      badge.className = "cookie-status-badge badge-warn";
      txt.textContent = t("cookie_missing");
      pathChip.textContent = state.config.cookiesFile;
    } else if (!cs.valid) {
      badge.className = "cookie-status-badge badge-warn";
      txt.textContent = t("cookie_invalid");
      pathChip.textContent = state.config.cookiesFile;
    } else {
      badge.className = "cookie-status-badge badge-ok";
      txt.textContent = `${t("cookie_active")} • ${cs.cookieCount} / ${cs.domainCount} domains`;
      pathChip.textContent = state.config.cookiesFile;
      pathChip.title = state.config.cookiesFile;
    }
  }

  function renderModeUI() {
    const m = state.config.mode;
    document.querySelectorAll(".mode-card[data-mode]").forEach((card) => {
      card.classList.toggle("active", card.dataset.mode === m);
    });

    $("audioOptionsGroup").classList.toggle("hidden", m !== "audio_mp3");
    $("videoOptionsGroup").classList.toggle("hidden", m !== "video_hd");
    $("customOptionsGroup").classList.toggle("hidden", m !== "custom");
    $("wrapEmbedThumb").classList.remove("hidden");

    const vq = state.config.videoQuality;
    $("videoFlagsBadge").textContent =
      vq === "best" || !vq
        ? '-f "bv*+ba/b"'
        : `-f "bv*[height<=${vq}]+ba/b[height<=${vq}]"`;
  }

  function renderPlatform() {
    let platform = state.config.platform || "auto";
    if (platform === "auto") {
      const link = state.config.queueMode ? $("queueInput").value.trim().split(/\r?\n/)[0] : $("urlInput").value.trim();
      try {
        const host = new URL(link).hostname.toLowerCase();
        if (host === "tiktok.com" || host.endsWith(".tiktok.com")) platform = "tiktok";
      } catch (_) {}
    }
    document.body.dataset.platform = platform === "tiktok" ? "tiktok" : "youtube";
    $("tiktokTools").hidden = platform !== "tiktok";
    const status = [t("tiktok_ready"), t(state.tools.ffmpegFound ? "tiktok_impersonation" : "tiktok_no_ffmpeg")];
    if (!state.tools.chromeImpersonation && state.tools.ffmpegFound) status[1] = t("tiktok_no_impersonation");
    if (!state.tools.chromeImpersonation && !state.tools.ffmpegFound) status.push(t("tiktok_no_impersonation"));
    $("tiktokStatus").textContent = status.join(" · ");
    $("btnUpdateYtdlp").disabled = state.toolUpdating;
  }

  function syncFormFromConfig() {
    $("platformSelect").value = state.config.platform || "auto";
    renderPlatform();
    $("chkAutoUpdate").checked = Boolean(state.config.autoUpdate);
    $("inputMode").value = state.config.queueMode ? "queue" : "single";
    $("queueInput").value = state.config.queueText || "";
    renderInputMode();
    $("audioFormatSelect").value = state.config.audioFormat || "mp3";
    $("audioQualitySelect").value = state.config.audioQuality || "0";
    $("videoQualitySelect").value = state.config.videoQuality || "1080";
    $("videoContainerSelect").value = state.config.videoContainer || "mp4";
    $("cookieBrowserSelect").value = state.config.cookieBrowser || "chrome";
    $("customFlagsInput").value = state.config.customFlags || "";
    $("chkNoPlaylist").checked = Boolean(state.config.noPlaylist);
    $("chkOrganizeChannel").checked = Boolean(state.config.organizeChannel);
    $("chkWriteThumb").checked = Boolean(state.config.writeThumbnail);
    $("chkEmbedThumb").checked = Boolean(state.config.embedThumbnail);
    $("chkEmbedMeta").checked = Boolean(state.config.embedMetadata);
    $("destPathText").textContent = state.config.outputDir || "";
    $("destPathText").title = state.config.outputDir || "";

    renderModeUI();
    renderCookieStatus();
  }

  function notifyConfigUpdate() {
    renderPlatform();
    postBridge({
      type: "update_config",
      config: state.config,
      url: state.config.queueMode ? ($("queueInput").value.split(/\r?\n/).find(x => x.trim()) || "").trim() : $("urlInput").value.trim()
    });
  }

  function renderInputMode() {
    const queue = Boolean(state.config.queueMode);
    $("singleUrlRow").hidden = queue;
    $("queueControls").hidden = !queue;
  }

  function makeQueue() {
    const links = $("queueInput").value.split(/\r?\n/).map(x => x.trim()).filter(Boolean);
    if (!links.length) return null;
    const used = new Set();
    const items = [];
    for (const link of links) {
      let url;
      try {
        url = new URL(link);
        if (!["http:", "https:"].includes(url.protocol) || /\s/.test(link)) return null;
      } catch (_) { return null; }
      let hash = 2166136261;
      for (let i = 0; i < link.length; i++) hash = Math.imul(hash ^ link.charCodeAt(i), 16777619) >>> 0;
      const base = (url.hostname.replace(/[^a-zA-Z0-9-]/g, "-").slice(0, 45) || "media") + " - " + hash.toString(16).padStart(8, "0");
      let folder = base;
      let suffix = 2;
      while (used.has(folder.toLowerCase())) folder = base + " - " + suffix++;
      used.add(folder.toLowerCase());
      items.push({ url: link, folder });
    }
    return items;
  }

  function startQueueItem() {
    const queue = state.queue;
    const item = queue.items[queue.index];
    $("queueStatus").hidden = false;
    $("queueStatus").textContent = t("queue_item") + " " + (queue.index + 1) + " / " + queue.items.length + " · " + item.folder;
    setProgressUI({ percent: 0, size: "--", speed: "--", eta: "--", phase: "initializing" });
    launchDownload(item.url, queue.config, item.folder);
  }

  function isChannelLink(link) {
    try {
      const u = new URL(link);
      if (!["https:", "http:"].includes(u.protocol) ||
          !["youtube.com", "www.youtube.com", "m.youtube.com"].includes(u.hostname.toLowerCase()) || u.port) return false;
      const parts = u.pathname.split("/").filter(Boolean);
      const base = parts[0] && parts[0].startsWith("@") && parts[0].length > 1 ? 1 :
        ["channel", "c", "user"].includes(parts[0]) && parts[1] ? 2 : 0;
      return Boolean(base && (parts.length === base || (parts.length === base + 1 &&
        ["videos", "shorts", "playlists", "streams", "featured"].includes(parts[base]))));
    } catch (_) { return false; }
  }

  function launchDownload(url, config, queueFolder = "") {
    if (config.organizeChannel && isChannelLink(url)) {
      if (!state.tools.ytdlpFound) {
        showToast(t("toast_missing_ytdlp"), "warn");
        if (state.queue) handleFinished({ exitCode: 1, phase: "error" });
        return;
      }
      state.channel = { config: Object.assign({}, config), queueFolder, preparing: true,
        cancelled: false, index: 0, failures: 0, sections: ["videos", "shorts", "playlists"] };
      setRunningState(true);
      $("queueStatus").hidden = false;
      $("queueStatus").textContent = t("channel_prepare");
      postBridge({ type: "prepare_channel", config, url, queueFolder });
    } else {
      postBridge({ type: "start_download", config, url, queueFolder });
    }
  }

  function startChannelSection() {
    const channel = state.channel;
    const section = channel.sections[channel.index];
    $("queueStatus").hidden = false;
    $("queueStatus").textContent = channel.name + " · " + (channel.index + 1) + " / 3";
    setProgressUI({ percent: 0, size: "--", speed: "--", eta: "--", phase: "initializing" });
    postBridge({ type: "start_download", config: channel.config, queueFolder: channel.queueFolder,
      channelFolder: channel.folder, channelSection: section,
      url: "https://www.youtube.com/channel/" + channel.id + "/" + section });
  }

  function handleFinished(msg) {
    if (state.channel) {
      const channel = state.channel;
      if (msg.exitCode !== 0 && !msg.aborted) channel.failures++;
      if (!msg.aborted && !channel.cancelled && channel.index + 1 < channel.sections.length) {
        channel.index++;
        startChannelSection();
        return;
      }
      if (channel.cancelled) { msg.aborted = true; msg.phase = "aborted"; }
      if (channel.failures && !msg.aborted) { msg.exitCode = 1; msg.phase = "error"; }
      state.channel = null;
    }
    if (state.queue) {
      const queue = state.queue;
      if (msg.exitCode !== 0 && !msg.aborted) queue.failures++;
      if (!msg.aborted && queue.index + 1 < queue.items.length) {
        queue.index++;
        startQueueItem();
        return;
      }
      $("queueStatus").textContent = t(msg.aborted ? "queue_stopped" : "queue_finished") +
        " · " + t("queue_failed") + ": " + queue.failures;
      state.queue = null;
      if (queue.failures && !msg.aborted) { msg.exitCode = 1; msg.phase = "error"; }
    }
    setRunningState(false);
    if (state.drawer === "libraryDrawer") scanLibrary();
    if (state.drawer === "historyDrawer") postBridge({ type: "load_history" });
    state.activeProgressLineEl = null;
    updatePhaseUI(msg.phase || "completed");
    if (msg.aborted) {
      showToast(t("toast_aborted"), "warn");
      appendConsoleLine("[royal] Process aborted by user.", "warn", false);
    } else if (msg.exitCode === 0) {
      setProgressUI({ percent: 100, size: $("statSize").textContent, speed: "--", eta: "00:00", phase: "completed" });
      showToast(t("toast_done"), "success");
      appendConsoleLine("[royal] Process completed cleanly (exit code 0).", "royal", false);
    } else {
      const details = state.errors.join("\n");
      const key = /403|forbidden/i.test(details) ? "issue_403"
        : /requested format|no video formats|format is not available/i.test(details) ? "issue_format"
        : /ffmpeg|ffprobe|postprocess|merg(e|ing)/i.test(details) ? "issue_ffmpeg"
        : /timed out|connection|network|unable to download/i.test(details) ? "issue_network"
        : /extract|unsupported url|signature|nsig/i.test(details) ? "issue_extract" : "issue_unknown";
      $("issueText").textContent = t(key);
      $("downloadIssue").hidden = false;
      if (key === "issue_403" || key === "issue_extract") postBridge({ type: "recover_ytdlp" });
      appendConsoleLine("[royal] Process exited with code " + msg.exitCode + ".", "error", false);
    }
  }

  function closeDrawer() {
    if (!state.drawer) return;
    $(state.drawer).hidden = true;
    $("drawerScrim").hidden = true;
    if (state.drawerTrigger) {
      state.drawerTrigger.setAttribute("aria-expanded", "false");
      state.drawerTrigger.focus();
    }
    state.drawer = null;
    state.drawerTrigger = null;
  }

  function openDrawer(id, trigger) {
    if (state.drawer === id) { closeDrawer(); return; }
    closeDrawer();
    state.drawer = id;
    state.drawerTrigger = trigger;
    trigger.setAttribute("aria-expanded", "true");
    $("drawerScrim").hidden = false;
    $(id).hidden = false;
    $(id).querySelector("[data-close-drawer]").focus();
    if (id === "libraryDrawer") scanLibrary();
    else postBridge({ type: "load_history" });
  }

  function checkYtdlp() {
    if (state.toolUpdating) return;
    state.toolUpdating = true;
    renderPlatform();
    scheduleUpdate();
    postBridge({ type: "update_ytdlp" });
  }

  function scheduleUpdate() {
    if (updateTimer !== null) { clearTimeout(updateTimer); updateTimer = null; }
    $("btnApplyUpdate").disabled = state.running;
    if (state.updateVersion && state.config.autoUpdate && !state.running && !state.toolUpdating && !state.updateDeferred) {
      updateTimer = setTimeout(() => {
        updateTimer = null;
        if (!state.running && !state.toolUpdating && !state.updateDeferred) postBridge({ type: "apply_update" });
      }, 15000);
    }
  }

  function renderHistory() {
    const query = $("historySearch").value.trim().toLocaleLowerCase();
    const rows = document.createDocumentFragment();
    const channels = document.createDocumentFragment();
    for (const channel of state.history.channels.filter(x => (x.name || "").toLocaleLowerCase().includes(query)).slice(0, 200)) {
      const line = document.createElement("p");
      const total = channel.videos >= 0 && channel.shorts >= 0 ? channel.videos + channel.shorts : t("history_unknown");
      line.textContent = (channel.name || channel.id) + " · " + t("history_downloaded") + " " + channel.downloaded +
        " · " + t("history_listed") + " " + total;
      channels.appendChild(line);
    }
    for (const item of state.history.items.slice().reverse().filter(x =>
      ((x.title || "") + " " + (x.channel || "") + " " + (x.url || "")).toLocaleLowerCase().includes(query)).slice(0, 500)) {
      const row = document.createElement("tr");
      const date = typeof item.epoch === "number" ? new Date(item.epoch * 1000).toLocaleString(state.lang) : t("history_unknown");
      for (const value of [item.title || item.id, item.channel || t("history_unknown"), date]) {
        const cell = document.createElement("td"); cell.textContent = value; row.appendChild(cell);
      }
      const source = document.createElement("td");
      if (item.url && /^https?:\/\//i.test(item.url)) {
        const button = document.createElement("button");
        button.className = "btn-subtle compact";
        button.textContent = t("history_source");
        button.addEventListener("click", () => postBridge({ type: "open_history_url", url: item.url }));
        source.appendChild(button);
      }
      row.appendChild(source); rows.appendChild(row);
    }
    $("historyRows").replaceChildren(rows);
    $("historyChannels").replaceChildren(channels);
  }

  function formatBytes(bytes) {
    if (!Number.isFinite(bytes) || bytes < 0) return "--";
    const units = ["B", "KB", "MB", "GB", "TB"];
    let unit = 0;
    while (bytes >= 1024 && unit < units.length - 1) { bytes /= 1024; unit++; }
    return bytes.toFixed(unit ? 1 : 0) + " " + units[unit];
  }

  function formatDuration(seconds) {
    if (!Number.isFinite(seconds) || seconds <= 0) return "";
    const s = Math.floor(seconds);
    return Math.floor(s / 3600) + ":" + String(Math.floor(s / 60) % 60).padStart(2, "0") +
      ":" + String(s % 60).padStart(2, "0");
  }

  function renderLibrary() {
    const lib = state.library;
    const status = lib.error ? t("lib_error") : lib.scanning ? t("lib_scanning") : t("lib_done");
    $("libraryStatus").textContent = status + " · " + lib.items.length +
      (lib.limited ? " · " + t("lib_limited") : "") +
      (!lib.hasProbe && !lib.scanning && !lib.error ? " · " + t("lib_no_probe") : "");
    const formats = [...new Set(lib.items.map(x => x.format).filter(Boolean))].sort();
    const heights = [...new Set(lib.items.map(x => x.height).filter(x => x > 0))].sort((a, b) => b - a);
    $("librarySummary").textContent = formats.length ?
      formats.map(x => x.toUpperCase()).join(" · ") + (heights.length ? " | " + heights.map(x => x + "p").join(" · ") : "") :
      (!lib.scanning && !lib.error ? t("lib_empty") : "");
    const session = lib.session;
    $("librarySession").hidden = !session;
    if (session) {
      const labels = { running: "lib_running", interrupted: "lib_interrupted", completed: "lib_completed" };
      const when = session.updated ? new Date(session.updated * 1000).toLocaleString(state.lang) : "";
      const displayedStatus = session.status === "running" && !state.running ? "interrupted" : session.status;
      $("librarySessionText").textContent = [t(labels[displayedStatus] || "lib_unknown"),
        t("lib_progress") + " " + Math.round(session.percent || 0) + "%", when, session.destination || ""].filter(Boolean).join(" · ");
      $("btnResumeLibrary").hidden = session.status === "completed" || !session.url || !session.config;
      $("btnResumeLibrary").disabled = state.running;
    }
    const query = $("librarySearch").value.trim().toLocaleLowerCase();
    const sort = $("librarySort").value;
    const items = lib.items.filter(x => (x.name || "").toLocaleLowerCase().includes(query));
    items.sort((a, b) => (sort === "name" ? 0 : (b[sort] || 0) - (a[sort] || 0)) ||
      (a.name || "").localeCompare(b.name || "", state.lang));
    const fragment = document.createDocumentFragment();
    for (const item of items.slice(0, 500)) {
      const row = document.createElement("tr");
      const qualityParts = [];
      if (item.height) qualityParts.push(item.width + " × " + item.height + " (" + item.height + "p)");
      if (item.codecs) qualityParts.push(item.codecs);
      if (item.bitrate > 0) qualityParts.push(Math.round(item.bitrate / 1000) + " kbps");
      if (item.duration > 0) qualityParts.push(formatDuration(item.duration));
      const quality = qualityParts.join(" · ") || t("lib_unknown");
      for (const value of [item.name, (item.format || "").toUpperCase(), quality,
          formatBytes(item.bytes), t(item.partial ? "lib_partial" : "lib_complete")]) {
        const cell = document.createElement("td");
        cell.textContent = value || "--";
        row.appendChild(cell);
      }
      row.title = [item.path, item.codecs].filter(Boolean).join(" · ");
      fragment.appendChild(row);
    }
    $("libraryRows").replaceChildren(fragment);
    if (items.length > 500) $("librarySummary").textContent += " · " + t("lib_showing") + " 500";
  }

  function scanLibrary() {
    postBridge({ type: "scan_library" });
  }

  let libraryRenderTimer = null;
  function scheduleLibraryRender() {
    if (libraryRenderTimer !== null) return;
    libraryRenderTimer = setTimeout(() => {
      libraryRenderTimer = null;
      renderLibrary();
    }, 150);
  }

  // Event Bindings
  function bindEvents() {
    document.querySelectorAll(".workspace-drawer").forEach(panel => document.querySelector(".app-shell").appendChild(panel));
    $("openLibrary").addEventListener("click", (e) => openDrawer("libraryDrawer", e.currentTarget));
    $("openHistory").addEventListener("click", (e) => openDrawer("historyDrawer", e.currentTarget));
    $("drawerScrim").addEventListener("click", closeDrawer);
    document.querySelectorAll("[data-close-drawer]").forEach(btn => btn.addEventListener("click", closeDrawer));
    document.addEventListener("keydown", (e) => {
      if (!state.drawer) return;
      if (e.key === "Escape") { e.preventDefault(); closeDrawer(); return; }
      if (e.key !== "Tab") return;
      const focusable = Array.from($(state.drawer).querySelectorAll("button:not([disabled]), input:not([disabled]), select:not([disabled]), a[href]"))
        .filter(el => el.getClientRects().length);
      if (!focusable.length) return;
      if (e.shiftKey && document.activeElement === focusable[0]) { e.preventDefault(); focusable.at(-1).focus(); }
      else if (!e.shiftKey && document.activeElement === focusable.at(-1)) { e.preventDefault(); focusable[0].focus(); }
    });
    $("btnCopyIssue").addEventListener("click", () => {
      postBridge({ type: "copy_text", text: $("issueText").textContent + "\n" + state.errors.join("\n") });
    });
    $("chkAutoUpdate").addEventListener("change", (e) => {
      state.config.autoUpdate = e.target.checked;
      state.updateDeferred = false;
      notifyConfigUpdate();
      scheduleUpdate();
      if (state.config.autoUpdate) postBridge({ type: "check_updates" });
    });
    $("btnCheckUpdates").addEventListener("click", () => {
      state.updateDeferred = false;
      postBridge({ type: "check_updates" });
    });
    $("btnApplyUpdate").addEventListener("click", () => {
      if (!state.running && state.updateVersion) postBridge({ type: "apply_update" });
    });
    $("btnDeferUpdate").addEventListener("click", () => {
      state.updateDeferred = true;
      scheduleUpdate();
      $("updateReady").hidden = true;
    });
    $("btnRefreshHistory").addEventListener("click", () => postBridge({ type: "load_history" }));
    $("historySearch").addEventListener("input", renderHistory);
    // Custom Window Drag & Controls
    const titleBar = $("titleBar");
    titleBar.addEventListener("mousedown", (e) => {
      if (e.button !== 0) return;
      if (e.target.closest(".no-drag, button, input, select")) return;
      postBridge({ type: "window_action", action: "drag" });
    });
    titleBar.addEventListener("dblclick", (e) => {
      if (e.target.closest(".no-drag, button")) return;
      postBridge({ type: "window_action", action: "maximize" });
    });

    $("btnMin").addEventListener("click", () => postBridge({ type: "window_action", action: "minimize" }));
    $("btnMax").addEventListener("click", () => postBridge({ type: "window_action", action: "maximize" }));
    $("btnClose").addEventListener("click", () => postBridge({ type: "window_action", action: "close" }));

    $("btnLang").addEventListener("click", () => {
      const next = state.lang === "en" ? "ar" : "en";
      applyLanguage(next);
      renderLibrary();
      notifyConfigUpdate();
    });

    $("pillYtdlp").addEventListener("click", checkYtdlp);
    $("pillFfmpeg").addEventListener("click", () => postBridge({ type: "browse_tool", tool: "ffmpeg" }));
    $("btnRefreshTools").addEventListener("click", () => postBridge({ type: "refresh_tools" }));
    $("platformSelect").addEventListener("change", (e) => {
      state.config.platform = e.target.value;
      notifyConfigUpdate();
    });
    $("btnUpdateYtdlp").addEventListener("click", checkYtdlp);

    $("inputMode").addEventListener("change", (e) => {
      state.config.queueMode = e.target.value === "queue";
      $("queueStatus").hidden = true;
      renderInputMode();
      notifyConfigUpdate();
    });
    $("queueInput").addEventListener("input", (e) => {
      state.config.queueText = e.target.value;
      notifyConfigUpdate();
    });
    $("btnPasteQueue").addEventListener("click", () => postBridge({ type: "paste_clipboard" }));

    $("urlInput").addEventListener("input", notifyConfigUpdate);
    $("urlInput").addEventListener("keydown", (e) => {
      if (e.key === "Enter" && !state.running) {
        $("btnDownload").click();
      }
    });
    $("btnClearUrl").addEventListener("click", () => {
      $("urlInput").value = "";
      $("urlInput").focus();
      notifyConfigUpdate();
    });
    $("btnPaste").addEventListener("click", () => postBridge({ type: "paste_clipboard" }));

    document.querySelectorAll(".seg-btn[data-cookie]").forEach((btn) => {
      btn.addEventListener("click", () => {
        state.config.cookieSource = btn.dataset.cookie;
        renderCookieStatus();
        notifyConfigUpdate();
      });
    });

    $("btnBrowseCookies").addEventListener("click", () => postBridge({ type: "browse_cookies" }));
    $("cookieBrowserSelect").addEventListener("change", (e) => {
      state.config.cookieBrowser = e.target.value;
      notifyConfigUpdate();
    });

    document.querySelectorAll(".mode-card[data-mode]").forEach((card) => {
      card.addEventListener("click", () => {
        state.config.mode = card.dataset.mode;
        renderModeUI();
        notifyConfigUpdate();
      });
    });

    $("audioFormatSelect").addEventListener("change", (e) => {
      state.config.audioFormat = e.target.value;
      notifyConfigUpdate();
    });
    $("audioQualitySelect").addEventListener("change", (e) => {
      state.config.audioQuality = e.target.value;
      notifyConfigUpdate();
    });
    $("videoQualitySelect").addEventListener("change", (e) => {
      state.config.videoQuality = e.target.value;
      renderModeUI();
      notifyConfigUpdate();
    });
    $("videoContainerSelect").addEventListener("change", (e) => {
      state.config.videoContainer = e.target.value;
      notifyConfigUpdate();
    });
    $("customFlagsInput").addEventListener("input", (e) => {
      state.config.customFlags = e.target.value;
      notifyConfigUpdate();
    });

    $("chkNoPlaylist").addEventListener("change", (e) => {
      state.config.noPlaylist = e.target.checked;
      notifyConfigUpdate();
    });
    $("chkOrganizeChannel").addEventListener("change", (e) => {
      state.config.organizeChannel = e.target.checked;
      notifyConfigUpdate();
    });
    $("chkWriteThumb").addEventListener("change", (e) => {
      state.config.writeThumbnail = e.target.checked;
      notifyConfigUpdate();
    });
    $("chkEmbedThumb").addEventListener("change", (e) => {
      state.config.embedThumbnail = e.target.checked;
      notifyConfigUpdate();
    });
    $("chkEmbedMeta").addEventListener("change", (e) => {
      state.config.embedMetadata = e.target.checked;
      notifyConfigUpdate();
    });

    $("btnBrowseFolder").addEventListener("click", () => {
      postBridge({ type: "browse_folder", initial: state.config.outputDir });
    });
    $("btnOpenFolder").addEventListener("click", () => {
      postBridge({ type: "open_folder", path: state.config.outputDir });
    });
    $("btnScanLibrary").addEventListener("click", scanLibrary);
    $("librarySearch").addEventListener("input", scheduleLibraryRender);
    $("librarySort").addEventListener("change", renderLibrary);
    $("btnResumeLibrary").addEventListener("click", () => {
      const session = state.library.session;
      if (state.running || !session || !session.url || !session.config) return;
      const folder = state.config.outputDir;
      const lang = state.lang;
      state.config = Object.assign({}, state.config, session.config, { outputDir: folder, lang });
      $("urlInput").value = session.url;
      syncFormFromConfig();
      setProgressUI({ percent: 0, size: "--", speed: "--", eta: "--", phase: "initializing" });
      postBridge({ type: "start_download", config: state.config, url: session.url });
    });

    $("btnCopyCmd").addEventListener("click", () => {
      postBridge({ type: "copy_text", text: $("cmdPreviewText").textContent });
    });

    $("btnDownload").addEventListener("click", () => {
      if (state.config.queueMode) {
        const items = makeQueue();
        if (!items) { showToast(t("queue_invalid"), "warn"); return; }
        if (!state.tools.ytdlpFound) { showToast(t("toast_missing_ytdlp"), "warn"); return; }
        state.queue = { items, index: 0, failures: 0, config: Object.assign({}, state.config) };
        setRunningState(true);
        startQueueItem();
        return;
      }
      const url = $("urlInput").value.trim();
      if (!url) {
        showToast(t("toast_missing_url"), "warn");
        $("urlInput").focus();
        return;
      }
      setProgressUI({ percent: 0, size: "--", speed: "--", eta: "--", phase: "initializing" });
      launchDownload(url, state.config);
    });

    $("btnAbort").addEventListener("click", () => {
      if (state.channel) state.channel.cancelled = true;
      postBridge({ type: "abort_download" });
    });

    $("btnClearLog").addEventListener("click", () => {
      $("consoleOutput").innerHTML = "";
      state.activeProgressLineEl = null;
    });

    // Listen to C++ Messages
    if (window.chrome && window.chrome.webview) {
      window.chrome.webview.addEventListener("message", (event) => {
        const msg = event.data;
        if (!msg || typeof msg !== "object") return;

        switch (msg.type) {
          case "init": {
            state.config = Object.assign({}, state.config, msg.config || {});
            state.tools = msg.tools || {};
            state.cookies = msg.cookies || {};
            syncFormFromConfig();
            applyLanguage(state.config.lang || "en");
            if (msg.preview) $("cmdPreviewText").textContent = msg.preview;
            setRunningState(Boolean(msg.running));
            updateMaxIcon(Boolean(msg.maximized));
            break;
          }
          case "history_data": {
            state.history = msg.data || { items: [], channels: [] };
            renderHistory();
            break;
          }
          case "update_ready": {
            state.updateVersion = msg.version || "";
            state.updateDeferred = false;
            $("updateReady").hidden = false;
            $("updateReadyText").textContent = t("update_ready") + " · " + state.updateVersion +
              (state.config.autoUpdate ? " · " + t("update_auto") : "");
            scheduleUpdate();
            break;
          }
          case "update_status": {
            const keys = { current: "update_current", error: "update_error", unavailable: "update_unavailable" };
            showToast(t(keys[msg.status] || "update_error"), msg.status === "current" ? "success" : "warn");
            break;
          }
          case "window_state": {
            updateMaxIcon(Boolean(msg.maximized));
            break;
          }
          case "tools_status": {
            const previousFfmpeg = state.tools.ffmpegPath;
            state.tools = msg.tools || {};
            if (msg.cookies) state.cookies = msg.cookies;
            renderToolsStatus();
            renderPlatform();
            renderCookieStatus();
            if (msg.preview) $("cmdPreviewText").textContent = msg.preview;
            if (previousFfmpeg !== state.tools.ffmpegPath && state.drawer === "libraryDrawer") scanLibrary();
            break;
          }
          case "ytdlp_update_done": {
            state.toolUpdating = false;
            renderPlatform();
            scheduleUpdate();
            appendConsoleLine(msg.output || "", msg.ok ? "info" : "error");
            showToast(t(msg.ok ? "ytdlp_update_ok" : "ytdlp_update_fail"), msg.ok ? "success" : "warn");
            postBridge({ type: "refresh_tools" });
            break;
          }
          case "library_begin": {
            if (msg.folder !== state.config.outputDir) break;
            state.library = { scanId: msg.scanId, items: [], session: msg.session || null,
              hasProbe: Boolean(msg.hasProbe), scanning: true, error: false, limited: false };
            renderLibrary();
            break;
          }
          case "library_batch": {
            if (msg.scanId !== state.library.scanId) break;
            if (Array.isArray(msg.items)) state.library.items.push(...msg.items);
            scheduleLibraryRender();
            break;
          }
          case "library_done": {
            if (msg.scanId !== state.library.scanId) break;
            state.library.scanning = false;
            state.library.error = Boolean(msg.error);
            state.library.limited = Boolean(msg.limited);
            renderLibrary();
            break;
          }
          case "preview": {
            if (msg.command !== undefined) $("cmdPreviewText").textContent = msg.command;
            if (msg.cookies) {
              state.cookies = msg.cookies;
              renderCookieStatus();
            }
            break;
          }
          case "clipboard_text": {
            if (msg.text) {
              if (state.config.queueMode) {
                const input = $("queueInput");
                input.value = [input.value.trim(), msg.text.trim()].filter(Boolean).join("\n");
                state.config.queueText = input.value;
              } else {
                $("urlInput").value = msg.text.trim();
              }
              notifyConfigUpdate();
            }
            break;
          }
          case "picked_folder": {
            if (msg.path) {
              state.config.outputDir = msg.path;
              state.library = { scanId: null, items: [], session: null, hasProbe: false, scanning: true, error: false, limited: false };
              renderLibrary();
              $("destPathText").textContent = msg.path;
              $("destPathText").title = msg.path;
            }
            if (msg.preview) $("cmdPreviewText").textContent = msg.preview;
            break;
          }
          case "picked_cookies": {
            if (msg.path) {
              state.config.cookiesFile = msg.path;
              state.config.cookieSource = "file";
            }
            if (msg.cookies) state.cookies = msg.cookies;
            renderCookieStatus();
            if (msg.preview) $("cmdPreviewText").textContent = msg.preview;
            break;
          }
          case "started": {
            setRunningState(true);
            renderLibrary();
            state.activeProgressLineEl = null;
            updatePhaseUI("initializing");
            break;
          }
          case "console": {
            appendConsoleLine(msg.line || "", msg.level || "info", Boolean(msg.replace));
            const line = msg.line || "";
            if (state.running && /ERROR|403|forbidden|ffmpeg.*not found|requested format|timed out/i.test(line)) {
              state.errors.push(line.slice(0, 1500));
              if (state.errors.length > 12) state.errors.shift();
            }
            break;
          }
          case "progress": {
            setProgressUI(msg);
            break;
          }
          case "channel_ready": {
            if (!state.channel) break;
            if (state.channel.cancelled) {
              handleFinished({ aborted: true, exitCode: 1, phase: "aborted" });
              break;
            }
            Object.assign(state.channel, { preparing: false, folder: msg.folder, name: msg.name, id: msg.id });
            if (!msg.icon) showToast(t("channel_icon_failed"), "warn");
            startChannelSection();
            break;
          }
          case "channel_failed": {
            if (!state.channel) break;
            const aborted = Boolean(msg.aborted || state.channel.cancelled);
            if (!aborted) showToast(t("channel_failed"), "error");
            state.channel = null;
            handleFinished({ aborted, exitCode: 1, phase: aborted ? "aborted" : "error" });
            break;
          }
          case "finished": {
            handleFinished(msg);
            break;
          }
          case "toast": {
            const k = msg.key ? `toast_${msg.key}` : "";
            showToast(k ? t(k) : (msg.text || ""), msg.level || "info");
            break;
          }
        }
      });
    }
  }

  document.addEventListener("DOMContentLoaded", () => {
    bindEvents();
    postBridge({ type: "ui_ready" });
  });
})();
