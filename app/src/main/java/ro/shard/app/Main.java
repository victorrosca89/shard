package ro.shard.app;
import android.app.*; import android.bluetooth.*; import android.content.*; import android.content.pm.PackageManager;
import android.media.AudioManager; import android.os.*; import android.text.InputType; import android.view.*; import android.widget.*;
import com.google.zxing.integration.android.*; import org.json.JSONObject;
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

  @Override public void onCreate(Bundle b) {
    super.onCreate(b);
    sp = getSharedPreferences("shard", 0);
    root = new LinearLayout(this); root.setOrientation(1); root.setBackgroundColor(0xff000000);
    face = new Face(this); root.addView(face, new LinearLayout.LayoutParams(-1, 0, 1));
    face.watch = sp.getBoolean("watch", true); face.aodFaces = sp.getBoolean("faces", false);
    panel = new LinearLayout(this); panel.setOrientation(1); panel.setPadding(32, 0, 32, 32);
    ScrollView sv = new ScrollView(this); sv.addView(panel); root.addView(sv, new LinearLayout.LayoutParams(-1, 0, 1));
    status = new TextView(this); status.setTextColor(-1); status.setGravity(Gravity.CENTER); panel.addView(status); say("Neconectat");
    button("Scanează QR (împerechere)", () -> new IntentIntegrator(this).setDesiredBarcodeFormats(IntentIntegrator.QR_CODE).setPrompt("Scanează codul de pe Shard").setBeepEnabled(false).initiateScan());
    button("Reconectează", () -> connect(sp.getString("mac", null)));
    button("Wi-Fi", () -> { nets.clear(); if (!ready) say("Conectează întâi Shard"); else { say("Caut rețele..."); send("t", "scan"); } });
    button("Mod ceas de birou (AOD)", () -> setAod(true));
    button("AOD: ceas / fețe", () -> { face.aodFaces = !face.aodFaces; sp.edit().putBoolean("faces", face.aodFaces).apply(); send("t", "aod", "v", face.aodFaces ? "eyes" : "clock"); say(face.aodFaces ? "AOD cu fețe" : "AOD cu ceas"); });
    button("Fata cu ceas: on / off", () -> { face.watch = !face.watch; sp.edit().putBoolean("watch", face.watch).apply(); say(face.watch ? "Fata cu ceas activă" : "Fata cu ceas oprită"); });
    for (String m : new String[]{"normal", "happy", "relaxed", "focus", "coding", "sleepy", "curious"})
      button("Stare: " + m, () -> { face.mood = m; send("t", "mood", "v", m); });
    face.setOnClickListener(v -> { if (face.aod) setAod(false); else send("t", "poke"); });
    setContentView(root);
    if (Build.VERSION.SDK_INT >= 31 && checkSelfPermission("android.permission.BLUETOOTH_CONNECT") != PackageManager.PERMISSION_GRANTED)
      requestPermissions(new String[]{"android.permission.BLUETOOTH_CONNECT"}, 1);
    else connect(sp.getString("mac", null));
    ui.post(new Runnable() { public void run() {
      boolean m = ((AudioManager) getSystemService(AUDIO_SERVICE)).isMusicActive();
      face.music = m;
      if (m != wasMusic && ready) { wasMusic = m; send("t", "media", "title", "Muzica", "playing", m); }
      ui.postDelayed(this, 1000);
    }});
  }
  void button(String s, Runnable r) {
    Button b = new Button(this); b.setText(s); b.setAllCaps(false); b.setTextColor(0xff000000);
    b.setBackgroundTintList(android.content.res.ColorStateList.valueOf(-1)); b.setOnClickListener(v -> r.run()); panel.addView(b);
  }
  void say(String s) { status.setText(s); }
  void setAod(boolean on) {
    face.aod = on; ((View) panel.getParent()).setVisibility(on ? View.GONE : View.VISIBLE);
    if (on) getWindow().addFlags(128); else getWindow().clearFlags(128);  // 128 = KEEP_SCREEN_ON
    getWindow().getDecorView().setSystemUiVisibility(on ? 5894 : 0);      // imersiv
  }
  @Override public void onBackPressed() { if (face.aod) setAod(false); else super.onBackPressed(); }
  @Override protected void onDestroy() { ui.removeCallbacksAndMessages(null); if (gatt != null) gatt.close(); super.onDestroy(); }
  @Override protected void onActivityResult(int rq, int rc, Intent d) {
    IntentResult r = IntentIntegrator.parseActivityResult(rq, rc, d);
    if (r == null || r.getContents() == null) return;
    Matcher m = Pattern.compile("ESP32://([0-9A-Fa-f:]{17})\\|PIN:(\\d{6})").matcher(r.getContents());
    if (!m.find()) { say("Cod QR necunoscut"); return; }
    pin = m.group(2); connect(m.group(1).toUpperCase(Locale.US));
  }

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
      else ui.post(() -> { if (g == gatt) { ready = false; say("Deconectat"); } g.close(); });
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
    ready = true; wasMusic = false; say("Conectat");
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
