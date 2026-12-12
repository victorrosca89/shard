package ro.shard.app;
import android.content.Context; import android.graphics.*; import android.os.SystemClock; import android.view.View;
import java.text.SimpleDateFormat; import java.util.*;

/** Aceeasi fata robot ca pe OLED (coordonate 128x64), plus ceasul AOD. */
public class Face extends View {
  public boolean music, aod, aodFaces;
  public String mood = "normal";
  private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
  private final float[] cur = {28, 26, 0, 0, 9};   // latime, inaltime, pleoapa, obraji, gura
  private float mix = 0; private long last;
  public Face(Context c) { super(c); }
  private void fill(int color) { p.setStyle(Paint.Style.FILL); p.setColor(color); }
  private void line(float w) { p.setStyle(Paint.Style.STROKE); p.setColor(Color.WHITE); p.setStrokeWidth(w); p.setStrokeCap(Paint.Cap.ROUND); p.setStrokeJoin(Paint.Join.ROUND); }
  @Override protected void onDraw(Canvas c) {
    long t = SystemClock.uptimeMillis(); float dt = Math.min(100, t - last); last = t;
    c.drawColor(Color.BLACK);
    float k = Math.min(getWidth() / 140f, getHeight() / 76f);
    c.translate(getWidth() / 2f + (aod ? (float) Math.sin(t / 60000.0) * 10 : 0), getHeight() / 2f);
    c.scale(k, k); c.translate(-64, -32);
    if (aod && !aodFaces && !music) clock(c); else face(c, t, dt);
    postInvalidateOnAnimation();
  }
  private void face(Canvas c, long t, float dt) {
    boolean sleepy = !music && mood.equals("sleepy"), yawn = sleepy && t % 6000 > 4600;
    float[] to = mood.equals("happy") ? new float[]{28, 22, 0, .62f, 15} : mood.equals("relaxed") ? new float[]{30, 24, .42f, 0, 8}
        : mood.equals("focus") ? new float[]{30, 22, .15f, 0, 9} : mood.equals("coding") ? new float[]{24, 20, .1f, 0, 6}
        : sleepy ? new float[]{28, 24, .45f, 0, 6} : new float[]{28, 26, 0, 0, 9};
    float e = 1 - (float) Math.exp(-dt / 110);
    for (int i = 0; i < 5; i++) cur[i] += (to[i] - cur[i]) * e;
    mix += ((music ? 1 : 0) - mix) * (1 - (float) Math.exp(-dt / 220));
    float shut = 1 - Math.abs(mix * 2 - 1);                       // clipeste in timpul tranzitiei
    boolean tune = mix > .5f;
    long b = t % 4200; float open = b < 200 ? Math.abs(b - 100) / 100f : 1;
    if (sleepy) open *= yawn ? .15f : .65f + .3f * (float) Math.sin(t / 900.0);
    float h = Math.max(2, cur[1] * open * (1 - .9f * shut));
    float gx = tune || sleepy ? 0 : 6 * (float) Math.tanh(3 * Math.sin(t / 1700.0));
    float bob = mix * 3 * (float) Math.sin(t / 240.0);
    c.save(); c.translate(0, bob);
    for (int s = -1; s <= 1; s += 2) {
      float x = 64 + s * 27 + gx, y = 22;
      if (tune) {
        line(4); Path a = new Path(); a.moveTo(x - 11, y + 4); a.quadTo(x, y - 12 * (1 - shut), x + 11, y + 4); c.drawPath(a, p);
      } else {
        fill(Color.WHITE); c.drawRoundRect(x - cur[0] / 2, y - h / 2, x + cur[0] / 2, y + h / 2, 10, Math.min(10, h / 2), p);
        fill(Color.BLACK); c.drawRect(x - 17, y - h / 2 - 1, x + 17, y - h / 2 + cur[2] * h, p);
        if (cur[3] > .02f) c.drawCircle(x, y + h / 2 + 16 - cur[3] * h * .8f, 16, p);
      }
    }
    fill(Color.WHITE); c.drawRoundRect(61 + gx * .35f, 37, 67 + gx * .35f, 42, 2, 2, p);
    if (yawn) c.drawOval(59, 46, 69, 58, p);
    else { line(2); float w = cur[4]; c.drawArc(64 - w, 45, 64 + w, 56, 20, 140, false, p); }
    if (mix > .02f) {
      int al = (int) (255 * mix);
      line(3); p.setAlpha(al); c.drawArc(9, 1, 119, 55, 180, 180, false, p);
      fill(Color.WHITE); p.setAlpha(al); c.drawRoundRect(3, 22, 16, 46, 6, 6, p); c.drawRoundRect(112, 22, 125, 46, 6, 6, p);
    }
    c.restore();
    if (mix > .02f) for (int i = 0; i < 2; i++) {
      float q = ((t + i * 1700) % 3400) / 3400f, x = (i == 0 ? 26 : 100) + 3 * (float) Math.sin(q * 8), y = 66 - 24 * q;
      fill(Color.WHITE); p.setAlpha((int) (255 * mix * Math.sin(q * Math.PI)));
      c.drawCircle(x, y, 2.2f, p); c.drawRect(x + 1, y - 9, x + 2.4f, y, p); c.drawRect(x + 1, y - 9, x + 6, y - 7, p);
    }
    if (sleepy) for (int i = 0; i < 3; i++) {
      float q = ((t + i * 1500) % 4500) / 4500f;
      fill(Color.WHITE); p.setAlpha((int) (255 * Math.sin(q * Math.PI))); p.setTextSize(6 + 7 * q); c.drawText("z", 104 + 14 * q, 40 - 38 * q, p);
    }
  }
  private void clock(Canvas c) {
    Date d = new Date(); fill(Color.WHITE); p.setTextAlign(Paint.Align.CENTER);
    p.setTypeface(Typeface.create("sans-serif-thin", Typeface.NORMAL));
    p.setTextSize(44); c.drawText(new SimpleDateFormat("HH:mm", Locale.US).format(d), 64, 42, p);
    p.setTextSize(8); c.drawText(new SimpleDateFormat("EEEE, d MMMM", new Locale("ro")).format(d), 64, 58, p);
    p.setTextAlign(Paint.Align.LEFT);
  }
}
