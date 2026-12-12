package ro.shard.app;
import android.app.*; import android.bluetooth.*; import android.content.*; import android.content.pm.PackageManager;
import android.media.AudioManager; import android.media.MediaMetadata; import android.media.session.*; import android.net.Uri; import android.provider.Settings; import android.graphics.Typeface; import android.graphics.drawable.GradientDrawable; import android.os.*; import android.text.InputType; import android.view.*; import android.widget.*;
import com.google.mlkit.vision.barcode.common.Barcode; import com.google.mlkit.vision.codescanner.*; import org.json.JSONObject;
import java.nio.charset.StandardCharsets; import java.security.SecureRandom; import java.util.*; import java.util.regex.*;
import java.io.InputStream; import java.net.*; import java.text.Normalizer; import javax.crypto.Mac; import javax.crypto.spec.SecretKeySpec;

@SuppressWarnings({"deprecation", "MissingPermission"})
public class Main extends Activity {
  static final UUID SVC = id(1), CMD = id(2), EVT = id(3), CCCD = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb");
  static UUID id(int n) { return UUID.fromString("5d4a000" + n + "-7c1e-4b2a-9f3d-534841524400"); }
  final Handler ui = new Handler(Looper.getMainLooper());
  final ArrayDeque<byte[]> queue = new ArrayDeque<>();
  final List<String> nets = new ArrayList<>();
  BluetoothGatt gatt; BluetoothGattCharacteristic cmd;
  SharedPreferences sp; Face face; TextView status; LinearLayout root, panel;
  boolean writing, ready; static Main live; String lastMedia = ""; long ticks, lastNoteAt; String lastNote = "";
  byte[] an, dn, key; String mac, pin;

  boolean shown;
  @Override public void onCreate(Bundle b) {
    super.onCreate(b); live = this;
    sp = getSharedPreferences("shard", 0);
    face = new Face(this); face.mood = sp.getString("mood", "normal");
    face.look = (x, y, blink) -> { if (ready && queue.size() < 2) send("t", "sync", "x", x, "y", y, "b", blink); };
    face.setOnClickListener(v -> send("t", "poke"));
    getWindow().setStatusBarColor(0xff000000); getWindow().setNavigationBarColor(0xff000000);
    show(false);
    if (!sp.getBoolean("seen2", false)) { help(); sp.edit().putBoolean("seen2", true).apply(); }
    if (allowed()) connect(sp.getString("mac", null));
    ui.post(new Runnable() { public void run() { tick(); ui.postDelayed(this, 1000); } });
  }
  void tick() {
    AudioManager am = (AudioManager) getSystemService(AUDIO_SERVICE);
    String title = "", artist = ""; long pos = 0, dur = 0; boolean playing = am.isMusicActive();
    try {  // merge doar daca accesul la notificari este permis
      for (android.media.session.MediaController c : ((MediaSessionManager) getSystemService(MEDIA_SESSION_SERVICE)).getActiveSessions(new ComponentName(this, Notes.class))) {
        MediaMetadata md = c.getMetadata(); PlaybackState st = c.getPlaybackState();
        if (md == null) continue;
        title = clean(md.getString(MediaMetadata.METADATA_KEY_TITLE), 36); artist = clean(md.getString(MediaMetadata.METADATA_KEY_ARTIST), 22);
        dur = Math.max(0, md.getLong(MediaMetadata.METADATA_KEY_DURATION) / 1000);
        if (st != null) pos = Math.max(0, st.getPosition() / 1000);
        break;
      }
    } catch (SecurityException ignored) { }
    face.music = playing;
    String now = title + artist + playing;
    ticks++;
    if (!ready) return;
    if (!now.equals(lastMedia) || (playing && ticks % 10 == 0)) {
      lastMedia = now; send("t", "media", "title", title.isEmpty() ? "Muzica" : title, "artist", artist, "playing", playing, "pos", pos, "dur", dur);
    }
    if (ticks % 600 == 0) sendTime();
    if (ticks % 1800 == 0) weather();
  }
  static String clean(String s, int max) {
    if (s == null) return "";
    s = Normalizer.normalize(s, Normalizer.Form.NFD).replaceAll("[^\\x20-\\x7e]", "");
    return s.length() > max ? s.substring(0, max) : s;
  }
  void note(String app, String title, String text) {
    ui.post(() -> {
      String all = app + title + text; long t = SystemClock.uptimeMillis();
      if (all.equals(lastNote) && t - lastNoteAt < 10000) return;
      lastNote = all; lastNoteAt = t; send("t", "notif", "app", clean(app, 11), "title", clean(title, 28), "text", clean(text, 60));
    });
  }
  void sendTime() { send("t", "time", "ts", System.currentTimeMillis() / 1000, "tz", TimeZone.getDefault().getOffset(System.currentTimeMillis()) / 60000); }
  static JSONObject get(String url) throws Exception {
    HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection(); c.setConnectTimeout(8000); c.setReadTimeout(8000);
    try (InputStream in = c.getInputStream(); Scanner sc = new Scanner(in, "UTF-8").useDelimiter("\\A")) { return new JSONObject(sc.next()); }
  }
  void weather() {
    String city = sp.getString("city", "");
    if (city.isEmpty()) return;
    new Thread(() -> {
      try {
        JSONObject g = get("https://geocoding-api.open-meteo.com/v1/search?count=1&name=" + URLEncoder.encode(city, "UTF-8")).getJSONArray("results").getJSONObject(0);
        JSONObject w = get("https://api.open-meteo.com/v1/forecast?current=temperature_2m,weather_code&latitude=" + g.getDouble("latitude") + "&longitude=" + g.getDouble("longitude")).getJSONObject("current");
        int code = w.getInt("weather_code"), temp = (int) Math.round(w.getDouble("temperature_2m"));
        String d = code == 0 ? "Senin" : code <= 3 ? "Nori" : code <= 48 ? "Ceata" : code <= 67 ? "Ploaie" : code <= 77 ? "Ninsoare" : code <= 82 ? "Averse" : code <= 86 ? "Ninsoare" : "Furtuna";
        ui.post(() -> { send("t", "wx", "temp", temp, "s", d); say(clean(city, 20) + ": " + temp + "\u00B0C, " + d); });
      } catch (Exception e) { ui.post(() -> say("Vremea nu e disponibilă")); }
    }).start();
  }
  void askCity() {
    EditText e = new EditText(this); e.setSingleLine(); e.setText(sp.getString("city", ""));
    new AlertDialog.Builder(this).setTitle("Orașul tău").setView(e).setPositiveButton("Salvează", (d, w) -> { sp.edit().putString("city", e.getText().toString().trim()).apply(); weather(); }).show();
  }
  void led(boolean on, boolean save) {
    int c = sp.getInt("color", -1);
    send("t", "led", "on", on, "r", (c >> 16) & 255, "g", (c >> 8) & 255, "b", c & 255, "br", sp.getInt("br", 128), "sv", save);
  }
  long lastLed; boolean flash;
  void colors() {
    LinearLayout l = new LinearLayout(this); l.setOrientation(1); l.setPadding(dp(16), dp(8), dp(16), 0);
    l.addView(new Wheel(this, sp.getInt("color", -1), (c, done) -> {
      sp.edit().putInt("color", c).apply();
      if (done || SystemClock.uptimeMillis() - lastLed > 150) { lastLed = SystemClock.uptimeMillis(); led(true, done); }
    }));
    text(l, "Luminozitate", 13, 0xffaaaaaa, 8);
    SeekBar sb = new SeekBar(this); sb.setMax(255); sb.setProgress(sp.getInt("br", 128)); l.addView(sb);
    sb.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
      public void onProgressChanged(SeekBar s, int v, boolean user) { sp.edit().putInt("br", v).apply(); }
      public void onStartTrackingTouch(SeekBar s) { }
      public void onStopTrackingTouch(SeekBar s) { led(true, true); }
    });
    new AlertDialog.Builder(this).setTitle("Culoare LED și lanternă").setView(l).setPositiveButton("Gata", null).setNegativeButton("Stinge LED", (d, w) -> led(false, true)).show();
  }
  void notifAccess() {
    new AlertDialog.Builder(this).setTitle("Notificări și player").setMessage("Activează „Shard” în lista următoare. Dacă apare blocat: Setări → Aplicații → Shard → ⋮ → Permite setările restricționate, apoi încearcă din nou.")
      .setPositiveButton("Deschide lista", (d, w) -> startActivity(new Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS)))
      .setNegativeButton("Info aplicație", (d, w) -> startActivity(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:" + getPackageName())))).show();
  }
  void key(int code) {
    AudioManager am = (AudioManager) getSystemService(AUDIO_SERVICE);
    am.dispatchMediaKeyEvent(new KeyEvent(KeyEvent.ACTION_DOWN, code)); am.dispatchMediaKeyEvent(new KeyEvent(KeyEvent.ACTION_UP, code));
  }
  int dp(int v) { return Math.round(v * getResources().getDisplayMetrics().density); }
  GradientDrawable box(int fill, int stroke, int radius) {
    GradientDrawable g = new GradientDrawable(); g.setColor(fill); g.setCornerRadius(dp(radius));
    if (stroke != 0) g.setStroke(dp(1), stroke); return g;
  }
  TextView text(ViewGroup to, String s, int size, int color, int top) {
    TextView t = new TextView(this); t.setText(s); t.setTextSize(size); t.setTextColor(color); t.setGravity(Gravity.CENTER);
    LinearLayout.LayoutParams l = new LinearLayout.LayoutParams(-1, -2); l.topMargin = dp(top); to.addView(t, l); return t;
  }
  TextView tap(ViewGroup to, String s, boolean primary, Runnable r) {
    TextView t = text(to, s, 16, primary ? 0xff000000 : 0xffffffff, 10);
    t.setBackground(box(primary ? 0xffffffff : 0xff111111, primary ? 0 : 0xff2a2a2a, 18));
    t.setPadding(dp(18), dp(17), dp(18), dp(17));
    if (primary) t.setTypeface(Typeface.DEFAULT_BOLD);
    t.setOnClickListener(v -> r.run()); return t;
  }
  FrameLayout stage;
  /** Doua ecrane: imperechere, apoi (doar conectat) comenzile. */
  void show(boolean connected) {
    shown = connected;
    if (face.getParent() != null) ((ViewGroup) face.getParent()).removeView(face);
    root = new LinearLayout(this); root.setOrientation(1);
    root.setBackground(new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, new int[]{0xff000000, 0xff000000, 0xff151515}));
    TextView title = text(root, "SHARD", 26, 0xffffffff, 18);
    title.setTypeface(Typeface.create("sans-serif-thin", Typeface.NORMAL)); title.setLetterSpacing(.6f);
    status = text(root, connected ? "\u25CF  Conectat" : "\u25CB  Neconectat", 12, 0xffbbbbbb, 8);
    status.setBackground(box(0xff101010, 0xff262626, 30)); status.setPadding(dp(16), dp(7), dp(16), dp(7));
    LinearLayout.LayoutParams sl = (LinearLayout.LayoutParams) status.getLayoutParams(); sl.width = -2; sl.gravity = Gravity.CENTER_HORIZONTAL;
    stage = new FrameLayout(this); stage.addView(face); frame();
    root.addView(stage, new LinearLayout.LayoutParams(-1, 0, 1));
    panel = new LinearLayout(this); panel.setOrientation(1); panel.setPadding(dp(20), 0, dp(20), dp(20));
    ScrollView sv = new ScrollView(this); sv.addView(panel);
    root.addView(sv, new LinearLayout.LayoutParams(-1, connected ? 0 : -2, connected ? 1.5f : 0));
    if (!connected) {
      text(panel, "Bun venit.", 30, 0xffffffff, 0).setTypeface(Typeface.create("sans-serif-light", Typeface.NORMAL));
      String[] steps = {"Pe Shard deschide Pairing", "Scanează codul de pe ecran", "Ține apăsat butonul de pe Shard"};
      for (int n = 0; n < 3; n++) {
        TextView t = text(panel, (n + 1) + "     " + steps[n], 14, 0xffcccccc, 8);
        t.setGravity(Gravity.START); t.setPadding(dp(18), dp(13), dp(18), dp(13)); t.setBackground(box(0xff0c0c0c, 0xff202020, 16));
      }
      tap(panel, "Scanează codul QR", true, this::scan);
      if (sp.contains("mac")) tap(panel, "Reconectează", false, () -> { if (allowed()) connect(sp.getString("mac", null)); });
      tap(panel, "Cum se folosește?", false, this::help);
    } else {
      HorizontalScrollView hs = new HorizontalScrollView(this); hs.setHorizontalScrollBarEnabled(false);
      LinearLayout row = new LinearLayout(this); hs.addView(row); panel.addView(hs);
      String[] ids = {"normal", "happy", "relaxed", "focus", "coding", "sleepy"}, names = {"Normal", "Fericit", "Relaxat", "Focus", "Coding", "Somnoros"};
      TextView[] chips = new TextView[ids.length];
      for (int i = 0; i < ids.length; i++) {
        final int n = i;
        chips[i] = tap(row, names[i], false, () -> {
          face.mood = ids[n]; sp.edit().putString("mood", ids[n]).apply(); send("t", "mood", "v", ids[n]);
          for (int j = 0; j < chips.length; j++) chip(chips[j], j == n);
        });
        LinearLayout.LayoutParams l = new LinearLayout.LayoutParams(-2, -2); l.rightMargin = dp(8); chips[i].setLayoutParams(l);
        chip(chips[i], ids[i].equals(face.mood));
      }
      LinearLayout a = pair(), b = pair(), c = pair(), d = pair();
      tile(a, "\u266B\nPlayer pe Shard", true, () -> send("t", "player"));
      tile(a, "\u25C9\nCuloare LED", false, this::colors);
      tile(b, "\u2600\nLanternă", false, () -> send("t", "flash", "on", flash = !flash));
      tile(b, "\u2301\nWi-Fi", false, () -> { nets.clear(); say("Caut rețele..."); send("t", "scan"); });
      tile(c, "\u2709\nNotificări", false, this::notifAccess);
      tile(c, "\u2601\nVreme", false, this::askCity);
      tile(d, "\u25D0\nEcran: " + (sp.getBoolean("faces", true) ? "Față" : "Ceas"), false, () -> {
        boolean f = !sp.getBoolean("faces", true); sp.edit().putBoolean("faces", f).apply(); send("t", "aod", "v", f ? "eyes" : "clock"); show(true);
      });
      tile(d, "?\nTutorial", false, this::help);
      text(panel, "Uită acest Shard", 13, 0xff777777, 18).setOnClickListener(v -> { send("t", "unpair"); sp.edit().remove("mac").remove("id").remove("key").apply(); ready = false; show(false); });
    }
    for (int i = 0; i < panel.getChildCount(); i++) {
      View v = panel.getChildAt(i); v.setAlpha(0); v.setTranslationY(dp(24));
      v.animate().alpha(1).translationY(0).setStartDelay(60L * i).setDuration(420);
    }
    setContentView(root);
  }
  void frame() {
    LinearLayout.LayoutParams l = new LinearLayout.LayoutParams(-1, 0, 1);
    l.setMargins(dp(20), dp(14), dp(20), dp(14));
    stage.setLayoutParams(l); stage.setPadding(dp(8), dp(8), dp(8), dp(8)); stage.setBackground(box(0xff000000, 0xff333333, 32));
  }
  LinearLayout pair() { LinearLayout r = new LinearLayout(this); panel.addView(r); return r; }
  void tile(LinearLayout row, String s, boolean primary, Runnable r) {
    TextView t = tap(row, s, primary, r);
    LinearLayout.LayoutParams l = new LinearLayout.LayoutParams(0, dp(92), 1); l.setMargins(dp(5), dp(10), dp(5), 0); t.setLayoutParams(l);
  }
  void chip(TextView t, boolean on) { t.setBackground(box(on ? 0xffffffff : 0xff111111, on ? 0 : 0xff2a2a2a, 30)); t.setTextColor(on ? 0xff000000 : 0xffffffff); }
  void help() {
    String[] titles = {"Conectare", "Butonul de pe Shard", "Player și notificări", "LED și lanternă", "Vreme și oră", "Wi-Fi"};
    String[] body = {
      "1. Pe Shard deschide Pairing.\n2. Scanează codul QR.\n3. Ține apăsat butonul de pe Shard.\nData viitoare se conectează singur.",
      "Butonul BOOT:\n• scurt: următorul\n• ținut apăsat: alege\n• dublu: înapoi",
      "Apasă Notificări și permite accesul. În player pe Shard: ținut apăsat = play/pauză, scurt = următoarea, dublu = meniu.\nFuncționează cât timp aplicația e deschisă sau în fundal.",
      "Alege culoarea pe roată. Lanterna folosește aceeași culoare.",
      "Ora se trimite automat de la telefon. Apasă Vreme și scrie orașul.",
      "Apasă Wi-Fi, alege rețeaua (2,4 GHz) și scrie parola."};
    new AlertDialog.Builder(this).setTitle("Tutorial").setItems(titles, (d, i) ->
      new AlertDialog.Builder(this).setTitle(titles[i]).setMessage(body[i]).setPositiveButton("Înapoi", (x, y) -> help()).setNegativeButton("Închide", null).show()
    ).setNegativeButton("Închide", null).show();
  }
  boolean allowed() {
    if (Build.VERSION.SDK_INT < 31 || checkSelfPermission("android.permission.BLUETOOTH_CONNECT") == PackageManager.PERMISSION_GRANTED) return true;
    requestPermissions(new String[]{"android.permission.BLUETOOTH_CONNECT"}, 1); return false;
  }
  @Override public void onRequestPermissionsResult(int rq, String[] p, int[] r) {
    if (r.length > 0 && r[0] == PackageManager.PERMISSION_GRANTED) { if (pin == null) connect(sp.getString("mac", null)); else connect(mac); }
    else say("Permite accesul la dispozitive din apropiere");
  }
  void scan() {
    GmsBarcodeScanning.getClient(this, new GmsBarcodeScannerOptions.Builder().setBarcodeFormats(Barcode.FORMAT_QR_CODE).build())
      .startScan().addOnSuccessListener(code -> {
        Matcher m = Pattern.compile("ESP32://([0-9A-Fa-f:]{17})\\|PIN:(\\d{6})").matcher(String.valueOf(code.getRawValue()));
        if (!m.find()) { say("Acesta nu este un cod Shard"); return; }
        pin = m.group(2); mac = m.group(1).toUpperCase(Locale.US);
        if (allowed()) connect(mac);
      }).addOnFailureListener(e -> say("Scanner: " + e.getMessage()));
  }
  void say(String s) { status.setText(s); }
  @Override protected void onDestroy() { live = null; ui.removeCallbacksAndMessages(null); if (gatt != null) gatt.close(); super.onDestroy(); }

  void connect(String address) {
    BluetoothAdapter a = BluetoothAdapter.getDefaultAdapter();
    if (address == null) return;
    if (a == null || !a.isEnabled()) { say("Pornește Bluetooth"); return; }
    if (gatt != null) gatt.close();
    mac = address; rx.setLength(0); ready = false; writing = false; queue.clear(); say("Conectare...");
    ui.postDelayed(() -> { if (!ready && mac.equals(address) && status.getText().toString().startsWith("Conectare")) say("Shard nu răspunde. Deschide din nou Pairing."); }, 25000);
    gatt = a.getRemoteDevice(address).connectGatt(this, false, cb, BluetoothDevice.TRANSPORT_LE);
  }
  final BluetoothGattCallback cb = new BluetoothGattCallback() {
    public void onConnectionStateChange(BluetoothGatt g, int s, int state) {
      if (state == BluetoothProfile.STATE_CONNECTED) g.requestMtu(247);
      else ui.post(() -> { if (g == gatt) { ready = false; if (shown) show(false); say("Deconectat"); } g.close(); });
    }
    public void onMtuChanged(BluetoothGatt g, int mtu, int s) { g.discoverServices(); }
    public void onServicesDiscovered(BluetoothGatt g, int s) {
      BluetoothGattService v = g.getService(SVC);
      if (v == null) { ui.post(() -> say("Nu este un Shard")); return; }
      cmd = v.getCharacteristic(CMD);
      BluetoothGattCharacteristic e = v.getCharacteristic(EVT);
      g.setCharacteristicNotification(e, true);
      BluetoothGattDescriptor d = e.getDescriptor(CCCD);
      d.setValue(BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE); g.writeDescriptor(d);
    }
    public void onDescriptorWrite(BluetoothGatt g, BluetoothGattDescriptor d, int s) { ui.postDelayed(Main.this::hello, 900); }
    public void onCharacteristicWrite(BluetoothGatt g, BluetoothGattCharacteristic c, int s) { ui.post(() -> { writing = false; pump(); }); }
    public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c) {
      byte[] v = c.getValue().clone();
      ui.post(() -> incoming(v));
    }
  };
  final StringBuilder rx = new StringBuilder();
  void incoming(byte[] v) {
    if (v.length == 1 && v[0] == 1) { say("Firmware vechi pe Shard: încarcă noul .ino"); return; }
    String part = new String(v, StandardCharsets.UTF_8).replace("\u0000", "");
    if (rx.length() == 0 && !part.trim().startsWith("{")) { say("Date necunoscute de la Shard: " + hex(v)); return; }
    rx.append(part);
    if (!rx.toString().trim().endsWith("}")) { if (rx.length() > 600) rx.setLength(0); return; }
    String full = rx.toString().trim(); rx.setLength(0);
    try { receive(new JSONObject(full)); } catch (Exception e) { say("Răspuns greșit de la Shard: " + full); }
  }
  void send(Object... kv) {
    if (gatt == null || cmd == null || (!ready && !kv[1].toString().matches("(auth|pair)\\..*"))) return;
    try {
      JSONObject o = new JSONObject();
      for (int i = 0; i < kv.length; i += 2) o.put((String) kv[i], kv[i + 1]);
      queue.add(o.toString().getBytes(StandardCharsets.UTF_8)); pump();
    } catch (Exception e) { say(e.getMessage()); }
  }
  void pump() {
    if (writing || queue.isEmpty()) return;
    cmd.setValue(queue.peek()); writing = gatt.writeCharacteristic(cmd);
    if (writing) queue.poll(); else ui.postDelayed(this::pump, 250);
  }
  void hello() {
    an = new byte[16]; new SecureRandom().nextBytes(an);
    if (pin != null) send("t", "pair.hello", "n", hex(an));
    else if (mac.equals(sp.getString("mac", null))) send("t", "auth.hello", "id", sp.getString("id", ""), "n", hex(an));
  }
  void receive(JSONObject m) throws Exception {
    byte[] mb = mac.getBytes(StandardCharsets.UTF_8);
    switch (m.optString("t")) {
      case "pair.challenge": dn = unhex(m.getString("n")); send("t", "pair.proof", "p", hex(hmac(pin.getBytes(), "SHARD-PAIR-1".getBytes(), an, dn, mb))); break;
      case "pair.wait": say("Acum ține apăsat butonul de pe Shard ca să confirmi"); break;
      case "pair.key": key = unhex(m.getString("k")); break;
      case "pair.ok":
        if (key == null || !Arrays.equals(unhex(m.getString("d")), hmac(pin.getBytes(), "SHARD-DEV-1".getBytes(), dn, an, mb, key))) { say("Verificare eșuată"); break; }
        sp.edit().putString("mac", mac).putString("id", m.getString("id")).putString("key", hex(key)).apply(); pin = null; online(); break;
      case "auth.challenge": dn = unhex(m.getString("n")); send("t", "auth.proof", "p", hex(hmac(unhex(sp.getString("key", "")), "SHARD-AUTH-1".getBytes(), an, dn))); break;
      case "auth.ok":
        if (Arrays.equals(unhex(m.getString("d")), hmac(unhex(sp.getString("key", "")), "SHARD-AUTH-DEV".getBytes(), dn, an))) online(); else say("Dispozitiv neverificat"); break;
      case "pair.err": case "auth.err": pin = null; say("Eroare: " + m.optString("c") + ". Scanează din nou QR."); break;
      case "mctl": { String a = m.optString("a"); key(a.equals("next") ? KeyEvent.KEYCODE_MEDIA_NEXT : a.equals("prev") ? KeyEvent.KEYCODE_MEDIA_PREVIOUS : KeyEvent.KEYCODE_MEDIA_PLAY_PAUSE); break; }
      case "net": if (!nets.contains(m.getString("s"))) nets.add(m.getString("s")); break;
      case "scan.end": chooseWifi(); break;
      case "wifi": say(m.optBoolean("ok") ? "Shard e pe Wi-Fi: " + m.optString("ip") : "Wi-Fi: conectare eșuată"); break;
    }
  }
  void online() {
    ready = true; lastMedia = ""; show(true);
    sendTime(); send("t", "aod", "v", sp.getBoolean("faces", true) ? "eyes" : "clock"); send("t", "mood", "v", face.mood); weather();
  }
  void chooseWifi() {
    if (nets.isEmpty()) { say("Nicio rețea găsită"); return; }
    new AlertDialog.Builder(this).setTitle("Alege rețeaua").setItems(nets.toArray(new String[0]), (d, i) -> {
      EditText pass = new EditText(this); pass.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD);
      new AlertDialog.Builder(this).setTitle(nets.get(i)).setMessage("Parola").setView(pass)
        .setPositiveButton("Conectează", (x, y) -> { say("Shard se conectează..."); send("t", "wifi", "s", nets.get(i), "p", pass.getText().toString()); }).show();
    }).show();
  }
  static byte[] hmac(byte[] k, byte[]... parts) throws Exception {
    Mac m = Mac.getInstance("HmacSHA256"); m.init(new SecretKeySpec(k, "HmacSHA256"));
    for (byte[] x : parts) m.update(x); return m.doFinal();
  }
  static String hex(byte[] b) { StringBuilder s = new StringBuilder(); for (byte x : b) s.append(String.format("%02x", x & 255)); return s.toString(); }
  static byte[] unhex(String s) { byte[] b = new byte[s.length() / 2]; for (int i = 0; i < b.length; i++) b[i] = (byte) Integer.parseInt(s.substring(2 * i, 2 * i + 2), 16); return b; }
}
