package ro.shard.app;
import android.content.Context; import android.graphics.*; import android.os.SystemClock; import android.view.View;
import java.text.SimpleDateFormat; import java.util.*;

/** 0 ochi, 1 ceas, 2 fata cu muzica, 3 fata cu ceas de buzunar. Coordonate 200x200. */
public class Face extends View {
  public boolean music, watch = true, aodFaces = false, aod = false;
  public String mood = "normal";
  private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
  private int scene = 0, old = 0;
  private long since = now(), changed = 0;
  public Face(Context c) { super(c); }
  static long now() { return SystemClock.uptimeMillis(); }
  static float ease(float x) { x = Math.max(0, Math.min(1, x)); return x * x * (3 - 2 * x); }
  private int base() { return music ? 2 : mood.equals("sleepy") ? 4 : mood.equals("curious") ? 5 : (aod && !aodFaces) ? 1 : 0; }
  private void go(int s) { if (s != scene) { old = scene; scene = s; since = changed = now(); } }

  @Override protected void onDraw(Canvas c) {
    long t = now(), age = t - since;
    if (scene == 3) { if (age > 7500 || !watch) go(base()); }
    else if (watch && (!aod || aodFaces) && age > 10000) go(3);
    else if (scene != base()) go(base());
    float k = Math.min(getWidth(), getHeight()) / 200f, f = ease((now() - changed) / 900f);
    c.drawColor(Color.BLACK);
    c.translate(getWidth() / 2f + (aod ? (float) Math.sin(t / 60000.0) * 8 : 0), getHeight() / 2f);
    c.scale(k, k); c.translate(-100, -100);
    if (f < 1) layer(c, old, t, 1 - f, 1 - .12f * f);
    layer(c, scene, t, f, .88f + .12f * f);
    postInvalidateOnAnimation();
  }
  private void layer(Canvas c, int s, long t, float a, float z) {
    int n = c.saveLayerAlpha(-100, -100, 300, 300, (int) (255 * a));
    c.scale(z, z, 100, 100);
    if (s == 0) eyes(c, t); else if (s == 1) clock(c); else if (s < 4) girl(c, t, s == 2); else mooded(c, t, s == 4);
    c.restoreToCount(n);
  }
  private void fill() { p.setStyle(Paint.Style.FILL); p.setColor(Color.WHITE); }
  private void line(float w) { p.setStyle(Paint.Style.STROKE); p.setColor(Color.WHITE); p.setStrokeWidth(w); p.setStrokeCap(Paint.Cap.ROUND); }
  private void eyes(Canvas c, long t) {
    long b = t % 4200; float open = b < 200 ? Math.max(.08f, Math.abs(b - 100) / 100f) : 1;
    float h = (mood.equals("relaxed") ? 30 : mood.equals("coding") ? 34 : 50) * open, gx = (float) Math.sin(t / 1300.0) * 7;
    fill();
    for (int x : new int[]{55, 145}) c.drawRoundRect(x - 27 + gx, 90 - h / 2, x + 27 + gx, 90 + h / 2, 18, 18, p);
    if (mood.equals("happy")) { p.setColor(Color.BLACK); c.drawCircle(55 + gx, 135, 35, p); c.drawCircle(145 + gx, 135, 35, p); }
    line(4); c.drawArc(84, 115, 116, 140, 20, 140, false, p);
  }
  private void clock(Canvas c) {
    Date d = new Date(); fill(); p.setTextAlign(Paint.Align.CENTER);
    p.setTypeface(Typeface.create("sans-serif-thin", Typeface.NORMAL));
    p.setTextSize(62); c.drawText(new SimpleDateFormat("HH:mm", Locale.US).format(d), 100, 108, p);
    p.setTextSize(13); c.drawText(new SimpleDateFormat("EEEE, d MMMM", new Locale("ro")).format(d), 100, 136, p);
  }
  private void girl(Canvas c, long t, boolean listening) {
    float bob = (float) Math.sin(t / (listening ? 240.0 : 800.0)) * (listening ? 4 : 1.5f);
    c.save(); c.rotate(listening ? bob : 0, 100, 140); c.translate(0, bob);
    line(3);
    Path hair = new Path();
    hair.moveTo(48, 150); hair.cubicTo(30, 100, 45, 30, 100, 30); hair.cubicTo(155, 30, 170, 100, 152, 150);
    hair.moveTo(62, 80); hair.cubicTo(85, 78, 105, 65, 112, 48); hair.cubicTo(118, 68, 128, 78, 140, 82);
    c.drawPath(hair, p);
    c.drawArc(62, 48, 138, 138, 0, 180, false, p);
    c.drawLine(88, 137, 88, 152, p); c.drawLine(112, 137, 112, 152, p);
    c.drawArc(55, 150, 145, 220, 180, 180, false, p);
    if (listening) { c.drawArc(72, 90, 92, 102, 0, 180, false, p); c.drawArc(108, 90, 128, 102, 0, 180, false, p); }
    else { fill(); c.drawOval(77, 89, 87, 102, p); c.drawOval(113, 89, 123, 102, p); line(3); }
    c.drawArc(90, 108, 110, 122, 20, 140, false, p);
    if (listening) {
      c.drawArc(54, 38, 146, 140, 190, 160, false, p); fill();
      c.drawRoundRect(48, 80, 64, 114, 7, 7, p); c.drawRoundRect(136, 80, 152, 114, 7, 7, p);
    }
    c.restore();
    if (listening) for (int i = 0; i < 4; i++) {
      float q = ((t + i * 650) % 2600) / 2600f, x = (i % 2 == 0 ? 28 : 170) + (float) Math.sin(q * 6 + i) * 8, y = 125 - q * 100;
      fill(); p.setAlpha((int) (255 * Math.sin(q * Math.PI))); c.drawCircle(x, y, 5, p); c.drawRect(x + 3, y - 18, x + 5, y, p); c.drawRect(x + 3, y - 18, x + 12, y - 15, p);
    } else pocketWatch(c, t - since);
  }
  private void mooded(Canvas c, long t, boolean sleepy) {
    float w = (float) Math.sin(t / 900.0);
    c.save(); c.rotate(sleepy ? 5 + 4 * w : 7 * w, 100, 140);
    line(3); c.drawArc(45, 30, 155, 160, 150, 240, false, p); c.drawArc(62, 48, 138, 138, 0, 180, false, p);
    c.drawLine(62, 93, 62, 80, p); c.drawLine(138, 93, 138, 80, p); c.drawArc(62, 55, 138, 105, 180, 180, false, p);
    c.drawArc(55, 150, 145, 220, 180, 180, false, p);
    if (sleepy) {
      c.drawLine(74, 96, 90, 96, p); c.drawLine(110, 96, 126, 96, p); fill();
      if (t % 6000 > 4600) c.drawOval(92, 108, 108, 126, p); else c.drawRect(93, 116, 107, 119, p);
    } else {
      float x = (float) Math.sin(t / 600.0) * 3; fill(); c.drawCircle(82, 95, 8, p); c.drawCircle(118, 95, 10, p);
      p.setColor(Color.BLACK); c.drawCircle(82 + x, 95, 4, p); c.drawCircle(118 + x, 95, 4, p);
      line(3); c.drawCircle(100, 118, 5, p); c.drawLine(108, 79, 128, 74, p);
    }
    c.restore(); fill(); p.setTextAlign(Paint.Align.CENTER);
    if (sleepy) for (int i = 0; i < 3; i++) { float q = ((t + i * 900) % 2700) / 2700f; p.setTextSize(12 + 18 * q); c.drawText("z", 155 + 20 * q, 80 - 60 * q, p); }
    else { p.setTextSize(44); c.drawText("?", 172, 55 - 10 * Math.abs(w), p); }
  }
  private void pocketWatch(Canvas c, long age) {
    float in = ease((age - 500) / 1200f), open = ease((age - 1900) / 1100f) - ease((age - 5500) / 700f), out = ease((age - 6300) / 1100f);
    if (in <= 0 || out >= 1) return;
    float x = 145 + (100 - 145) * out, y = 215 - 60 * in - 60 * out, s = in * (1 - out);
    c.save(); c.translate(x, y); c.scale(s, s);
    p.setStyle(Paint.Style.FILL); p.setColor(Color.BLACK); c.drawCircle(0, 0, 30, p);
    line(3); c.drawCircle(0, 0, 30, p); c.drawCircle(0, -35, 5, p);
    for (int i = 0; i < 12; i++) { c.drawLine(0, -26, 0, -23, p); c.rotate(30); }
    Calendar n = Calendar.getInstance();
    float m = n.get(Calendar.MINUTE), h = n.get(Calendar.HOUR) + m / 60, sec = n.get(Calendar.SECOND) + n.get(Calendar.MILLISECOND) / 1000f;
    hand(c, h * 30, 14, 3); hand(c, m * 6, 21, 2); hand(c, sec * 6, 23, 1);
    float w = 30 * (float) Math.cos(open * Math.PI);  // capacul se rabate pe balamaua din stanga
    p.setStyle(Paint.Style.FILL); p.setColor(Color.BLACK);
    RectF lid = new RectF(Math.min(-30, -30 + w * 2), -30, Math.max(-30, -30 + w * 2), 30);
    c.drawOval(lid, p); line(3); c.drawOval(lid, p);
    c.restore();
  }
  private void hand(Canvas c, float deg, float len, float w) { line(w); c.save(); c.rotate(deg); c.drawLine(0, 0, 0, -len, p); c.restore(); }
}
