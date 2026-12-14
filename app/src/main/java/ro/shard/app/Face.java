package ro.shard.app;
import android.content.Context; import android.graphics.*; import android.os.SystemClock; import android.view.View;
import java.util.Random;

/** Fata robot (coordonate 128x64). Privirea si clipitul pleaca de aici si ajung si pe Shard. */
public class Face extends View {
  public interface Look { void on(int x, int y, boolean blink); }
  public Look look;
  public boolean music;
  public int bed = -1;
  public String mood = "normal";
  private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
  private final Random r = new Random();
  private float gx, gy, tx, ty; private long last, nextLook, nextBlink, blinkAt;
  public Face(Context c) { super(c); }
  private void fill(int color) { p.setStyle(Paint.Style.FILL); p.setColor(color); }
  private void line(float w) { p.setStyle(Paint.Style.STROKE); p.setColor(Color.WHITE); p.setStrokeWidth(w); p.setStrokeCap(Paint.Cap.ROUND); }
  @Override protected void onDraw(Canvas c) {
    long t = SystemClock.uptimeMillis(); float dt = Math.min(100, t - last); last = t;
    if (t >= nextLook) {
      boolean blink = t >= nextBlink;
      if (blink) { blinkAt = t; nextBlink = t + 3000 + r.nextInt(2500); }
      tx = r.nextInt(21) - 10; ty = r.nextInt(7) - 3; nextLook = t + 1200 + r.nextInt(1800);
      if (look != null) look.on((int) tx, (int) ty, blink);
    }
    float e = 1 - (float) Math.exp(-dt / 70); gx += (tx - gx) * e; gy += (ty - gy) * e;
    c.drawColor(Color.BLACK); c.save();
    float k = Math.min(getWidth() / 136f, getHeight() / 74f);
    c.translate(getWidth() / 2f, getHeight() / 2f); c.scale(k, k); c.translate(-64, -32);
    java.util.Calendar now = java.util.Calendar.getInstance();
    int min = now.get(11) * 60 + now.get(12);
    boolean night = bed >= 0 && (min - bed + 1440) % 1440 < 10;
    if (night && t % 7000 > 5000) {
      c.restore(); c.save(); c.translate(getWidth() / 2f, getHeight() / 2f); c.scale(k, k);
      fill(Color.WHITE); p.setTextSize(36); p.setTextAlign(Paint.Align.CENTER);
      c.drawText(String.format(java.util.Locale.US, "%02d:%02d", min / 60, min % 60), 0, 13 + (float) (60 * Math.exp(-(t % 7000 - 5000) / 140.0)), p);
      p.setTextAlign(Paint.Align.LEFT); c.restore(); postInvalidateOnAnimation(); return;
    }
    boolean sleepy = night || !music && mood.equals("sleepy");
    float open = t - blinkAt < 180 ? Math.abs(t - blinkAt - 90) / 90f : 1;
    float w = 28, h = 26, lid = 0, cheek = 0, mw = 9;
    if (mood.equals("happy")) { h = 22; cheek = .62f; mw = 15; }
    else if (mood.equals("relaxed")) { lid = .42f; h = 24; }
    else if (mood.equals("focus")) { h = 22; lid = .15f; }
    else if (mood.equals("coding")) { w = 24; h = 20; }
    else if (sleepy) { h = 24; lid = .45f; open *= .65f + .3f * (float) Math.sin(t / 900.0); }
    h = Math.max(2, h * open);
    c.save(); if (music) c.translate(0, 3 * (float) Math.sin(t / 240.0));
    for (int s = -1; s <= 1; s += 2) {
      float x = 64 + s * 27 + (music ? 0 : gx), y = 22 + (music ? 0 : gy);
      if (music) { line(4); Path a = new Path(); a.moveTo(x - 11, y + 4); a.quadTo(x, y - 12, x + 11, y + 4); c.drawPath(a, p); continue; }
      fill(Color.WHITE); c.drawRoundRect(x - w / 2, y - h / 2, x + w / 2, y + h / 2, 10, Math.min(10, h / 2), p);
      fill(Color.BLACK); c.drawRect(x - 17, y - h / 2 - 1, x + 17, y - h / 2 + lid * h, p);
      if (cheek > 0) c.drawCircle(x, y + h / 2 + 16 - cheek * h * .8f, 16, p);
    }
    fill(Color.WHITE); c.drawRoundRect(61 + gx * .3f, 37, 67 + gx * .3f, 42, 2, 2, p);
    if (music) c.drawArc(46, 34, 82, 58, 15, 150, false, p);   // zambet larg
    else { line(2); c.drawArc(64 - mw, 45, 64 + mw, 56, 20, 140, false, p); }
    c.restore();
    for (int i = 0; music && i < 4; i++) {
      float q = ((t + i * 800) % 3200) / 3200f, x = (i % 2 == 0 ? 6 : 116) + 4 * (float) Math.sin(q * 7 + i), y = 62 - 55 * q;
      fill(Color.WHITE); p.setAlpha((int) (255 * Math.sin(q * Math.PI)));
      c.drawCircle(x, y, 2.4f, p); c.drawRect(x + 1.2f, y - 10, x + 2.6f, y, p); c.drawRect(x + 1.2f, y - 10, x + 7, y - 7.5f, p);
    }
    if (sleepy) { fill(Color.WHITE); for (int i = 0; i < 3; i++) { float q = ((t + i * 1500) % 4500) / 4500f; p.setAlpha((int) (255 * Math.sin(q * Math.PI))); p.setTextSize(6 + 7 * q); c.drawText("z", 104 + 14 * q, 40 - 38 * q, p); } }
    c.restore(); postInvalidateOnAnimation();
  }
}
