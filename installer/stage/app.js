(() => {
  "use strict";

  const I18N = {
    en: {
      edition_badge: "ROYAL EDITION",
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
      item_prefix: "Item"
    },
    ar: {
      edition_badge: "الإصدار الملكي",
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
      item_prefix: "ملف"
    }
  };

  const state = {
    lang: "en",
    config: {
      lang: "en",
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
      embedMetadata: false
    },
    tools: {},
    cookies: {},
    running: false,
    phase: "idle",
    activeProgressLineEl: null
  };

  const $ = (id) => document.getElementById(id);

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
    const btnDl = $("btnDownload");
    const btnAb = $("btnAbort");
    btnDl.disabled = running;
    btnDl.classList.toggle("running", running);
    btnAb.disabled = !running;
    $("downloadBtnText").textContent = running ? t("running_engine") : t("run_engine");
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

  function syncFormFromConfig() {
    $("audioFormatSelect").value = state.config.audioFormat || "mp3";
    $("audioQualitySelect").value = state.config.audioQuality || "0";
    $("videoQualitySelect").value = state.config.videoQuality || "1080";
    $("videoContainerSelect").value = state.config.videoContainer || "mp4";
    $("cookieBrowserSelect").value = state.config.cookieBrowser || "chrome";
    $("customFlagsInput").value = state.config.customFlags || "";
    $("chkNoPlaylist").checked = Boolean(state.config.noPlaylist);
    $("chkWriteThumb").checked = Boolean(state.config.writeThumbnail);
    $("chkEmbedThumb").checked = Boolean(state.config.embedThumbnail);
    $("chkEmbedMeta").checked = Boolean(state.config.embedMetadata);
    $("destPathText").textContent = state.config.outputDir || "";
    $("destPathText").title = state.config.outputDir || "";

    renderModeUI();
    renderCookieStatus();
  }

  function notifyConfigUpdate() {
    postBridge({
      type: "update_config",
      config: state.config,
      url: $("urlInput").value.trim()
    });
  }

  // Event Bindings
  function bindEvents() {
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
      notifyConfigUpdate();
    });

    $("pillYtdlp").addEventListener("click", () => postBridge({ type: "browse_tool", tool: "ytdlp" }));
    $("pillFfmpeg").addEventListener("click", () => postBridge({ type: "browse_tool", tool: "ffmpeg" }));
    $("btnRefreshTools").addEventListener("click", () => postBridge({ type: "refresh_tools" }));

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

    $("btnCopyCmd").addEventListener("click", () => {
      postBridge({ type: "copy_text", text: $("cmdPreviewText").textContent });
    });

    $("btnDownload").addEventListener("click", () => {
      const url = $("urlInput").value.trim();
      if (!url) {
        showToast(t("toast_missing_url"), "warn");
        $("urlInput").focus();
        return;
      }
      setProgressUI({ percent: 0, size: "--", speed: "--", eta: "--", phase: "initializing" });
      postBridge({
        type: "start_download",
        config: state.config,
        url
      });
    });

    $("btnAbort").addEventListener("click", () => {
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
          case "window_state": {
            updateMaxIcon(Boolean(msg.maximized));
            break;
          }
          case "tools_status": {
            state.tools = msg.tools || {};
            if (msg.cookies) state.cookies = msg.cookies;
            renderToolsStatus();
            renderCookieStatus();
            if (msg.preview) $("cmdPreviewText").textContent = msg.preview;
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
              $("urlInput").value = msg.text.trim();
              notifyConfigUpdate();
            }
            break;
          }
          case "picked_folder": {
            if (msg.path) {
              state.config.outputDir = msg.path;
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
            state.activeProgressLineEl = null;
            updatePhaseUI("initializing");
            break;
          }
          case "console": {
            appendConsoleLine(msg.line || "", msg.level || "info", Boolean(msg.replace));
            break;
          }
          case "progress": {
            setProgressUI(msg);
            break;
          }
          case "finished": {
            setRunningState(false);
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
              showToast(t("toast_error"), "error");
              appendConsoleLine(`[royal] Process exited with code ${msg.exitCode}.`, "error", false);
            }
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
