package ro.shard.app;
import android.app.*; import android.bluetooth.*; import android.content.*; import android.content.pm.PackageManager;
import android.media.AudioManager; import android.graphics.Typeface; import android.graphics.drawable.GradientDrawable; import android.os.*; import android.text.InputType; import android.view.*; import android.widget.*;
import com.google.mlkit.vision.barcode.common.Barcode; import com.google.mlkit.vision.codescanner.*; import org.json.JSONObject;
import java.nio.charset.StandardCharsets; import java.security.SecureRandom; import java.util.*; import java.util.regex.*;
import javax.crypto.Mac; import javax.crypto.spec.SecretKeySpec;

@SuppressWarnings({"deprecation", "MissingPermission"})
public class Main extends Activity {
  static final UUID SVC = id(1), CMD = id(2), EVT = id(3), CCCD = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb");
  static UUID id(int n) { return UUID.fromString("5d4a000" + n + "-7c1e-4b2a-9f3d-534841524400"); }
  final Handler ui = new Handler(Looper.getMainLooper());
  final ArrayDeque<byte[]> queue = new ArrayDeque<>();
  final List<String> nets = new ArrayList<>();
  BluetoothGatt gatt; BluetoothGattCharacteristic cmd;
  SharedPreferences sp; Face face; TextView status; LinearLayout root, panel;
  boolean writing, ready, wasMusic;
  byte[] an, dn, key; String mac, pin;

  boolean shown;
  @Override public void onCreate(Bundle b) {
    super.onCreate(b);
    sp = getSharedPreferences("shard", 0);
    face = new Face(this); face.aodFaces = sp.getBoolean("faces", false);
    face.setOnClickListener(v -> { if (face.aod) setAod(false); else send("t", "poke"); });
    getWindow().setStatusBarColor(0xff000000); getWindow().setNavigationBarColor(0xff000000);
    show(false);
    if (allowed()) connect(sp.getString("mac", null));
    ui.post(new Runnable() { public void run() {
      boolean m = ((AudioManager) getSystemService(AUDIO_SERVICE)).isMusicActive();
      face.music = m;
      if (m != wasMusic && ready) { wasMusic = m; send("t", "media", "title", "Muzica", "playing", m); }
      ui.postDelayed(this, 1000);
    }});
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
  /** Doua ecrane: imperechere, apoi (doar conectat) comenzile. */
  void show(boolean connected) {
    shown = connected;
    if (face.getParent() != null) ((ViewGroup) face.getParent()).removeView(face);
    root = new LinearLayout(this); root.setOrientation(1); root.setBackgroundColor(0xff000000);
    text(root, "S H A R D", 15, 0xffffffff, 18).setTypeface(Typeface.DEFAULT_BOLD);
    status = text(root, connected ? "\u25CF  Conectat" : "Neconectat", 13, 0xff8a8a8a, 4);
    root.addView(face, new LinearLayout.LayoutParams(-1, 0, 1));
    panel = new LinearLayout(this); panel.setOrientation(1); panel.setPadding(dp(20), 0, dp(20), dp(20));
    ScrollView sv = new ScrollView(this); sv.addView(panel);
    root.addView(sv, new LinearLayout.LayoutParams(-1, connected ? 0 : -2, connected ? 1.2f : 0));
    if (!connected) {
      text(panel, "Conectează-ți Shard", 24, 0xffffffff, 0);
      text(panel, "Pe Shard deschide Pairing,\napoi scanează codul de pe ecranul lui.", 14, 0xff8a8a8a, 8);
      text(panel, "", 1, 0, 8);
      tap(panel, "Scanează codul QR", true, this::scan);
      if (sp.contains("mac")) tap(panel, "Reconectează", false, () -> { if (allowed()) connect(sp.getString("mac", null)); });
    } else {
      HorizontalScrollView hs = new HorizontalScrollView(this); hs.setHorizontalScrollBarEnabled(false);
      LinearLayout row = new LinearLayout(this); hs.addView(row); panel.addView(hs);
      String[] ids = {"normal", "happy", "relaxed", "focus", "coding", "sleepy"}, names = {"Normal", "Fericit", "Relaxat", "Focus", "Coding", "Somnoros"};
      TextView[] chips = new TextView[ids.length];
      for (int i = 0; i < ids.length; i++) {
        final int n = i;
        chips[i] = tap(row, names[i], false, () -> {
          face.mood = ids[n]; send("t", "mood", "v", ids[n]);
          for (int j = 0; j < chips.length; j++) chip(chips[j], j == n);
        });
        LinearLayout.LayoutParams l = new LinearLayout.LayoutParams(-2, -2); l.rightMargin = dp(8); chips[i].setLayoutParams(l);
        chip(chips[i], ids[i].equals(face.mood));
      }
      tap(panel, "Ceas de birou", true, () -> setAod(true));
      tap(panel, "Ecran AOD:  " + (face.aodFaces ? "Față" : "Ceas"), false, () -> {
        face.aodFaces = !face.aodFaces; sp.edit().putBoolean("faces", face.aodFaces).apply();
        send("t", "aod", "v", face.aodFaces ? "eyes" : "clock"); show(true);
      });
      tap(panel, "Wi-Fi", false, () -> { nets.clear(); say("Caut rețele..."); send("t", "scan"); });
      tap(panel, "Uită acest Shard", false, () -> { send("t", "unpair"); sp.edit().remove("mac").remove("id").remove("key").apply(); ready = false; show(false); });
    }
    setContentView(root);
  }
  void chip(TextView t, boolean on) { t.setBackground(box(on ? 0xffffffff : 0xff111111, on ? 0 : 0xff2a2a2a, 30)); t.setTextColor(on ? 0xff000000 : 0xffffffff); }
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
  void setAod(boolean on) {
    face.aod = on;
    for (int i = 0; i < root.getChildCount(); i++) if (root.getChildAt(i) != face) root.getChildAt(i).setVisibility(on ? View.GONE : View.VISIBLE);
    if (on) getWindow().addFlags(128); else getWindow().clearFlags(128);
    getWindow().getDecorView().setSystemUiVisibility(on ? 5894 : 0);
  }
  @Override public void onBackPressed() { if (face.aod) setAod(false); else super.onBackPressed(); }
  @Override protected void onDestroy() { ui.removeCallbacksAndMessages(null); if (gatt != null) gatt.close(); super.onDestroy(); }

  void connect(String address) {
    BluetoothAdapter a = BluetoothAdapter.getDefaultAdapter();
    if (address == null) return;
    if (a == null || !a.isEnabled()) { say("Pornește Bluetooth"); return; }
    if (gatt != null) gatt.close();
    mac = address; ready = false; writing = false; queue.clear(); say("Conectare...");
    gatt = a.getRemoteDevice(address).connectGatt(this, false, cb, BluetoothDevice.TRANSPORT_LE);
  }
  final BluetoothGattCallback cb = new BluetoothGattCallback() {
    public void onConnectionStateChange(BluetoothGatt g, int s, int state) {
      if (state == BluetoothProfile.STATE_CONNECTED) g.requestMtu(247);
      else ui.post(() -> { if (g == gatt) { ready = false; if (face.aod) setAod(false); if (shown) show(false); say("Deconectat"); } g.close(); });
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
      String s = new String(c.getValue(), StandardCharsets.UTF_8);
      ui.post(() -> { try { receive(new JSONObject(s)); } catch (Exception e) { say("Eroare: " + e.getMessage()); } });
    }
  };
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
    cmd.setValue(queue.poll()); writing = gatt.writeCharacteristic(cmd);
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
      case "pair.wait": say("Apasă butonul de pe Shard"); break;
      case "pair.key": key = unhex(m.getString("k")); break;
      case "pair.ok":
        if (key == null || !Arrays.equals(unhex(m.getString("d")), hmac(pin.getBytes(), "SHARD-DEV-1".getBytes(), dn, an, mb, key))) { say("Verificare eșuată"); break; }
        sp.edit().putString("mac", mac).putString("id", m.getString("id")).putString("key", hex(key)).apply(); pin = null; online(); break;
      case "auth.challenge": dn = unhex(m.getString("n")); send("t", "auth.proof", "p", hex(hmac(unhex(sp.getString("key", "")), "SHARD-AUTH-1".getBytes(), an, dn))); break;
      case "auth.ok":
        if (Arrays.equals(unhex(m.getString("d")), hmac(unhex(sp.getString("key", "")), "SHARD-AUTH-DEV".getBytes(), dn, an))) online(); else say("Dispozitiv neverificat"); break;
      case "pair.err": case "auth.err": pin = null; say("Eroare: " + m.optString("c") + ". Scanează din nou QR."); break;
      case "net": if (!nets.contains(m.getString("s"))) nets.add(m.getString("s")); break;
      case "scan.end": chooseWifi(); break;
      case "wifi": say(m.optBoolean("ok") ? "Shard e pe Wi-Fi: " + m.optString("ip") : "Wi-Fi: conectare eșuată"); break;
    }
  }
  void online() {
    ready = true; wasMusic = false; show(true);
    send("t", "time", "ts", System.currentTimeMillis() / 1000, "tz", TimeZone.getDefault().getOffset(System.currentTimeMillis()) / 60000);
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
