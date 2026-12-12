package ro.shard.app;
import android.app.Notification; import android.service.notification.*;
/** Primeste notificarile telefonului si le trimite pe Shard. */
public class Notes extends NotificationListenerService {
  @Override public void onNotificationPosted(StatusBarNotification n) {
    Notification x = n.getNotification();
    if (Main.live == null || n.isOngoing() || n.getPackageName().equals(getPackageName()) || (x.flags & Notification.FLAG_GROUP_SUMMARY) != 0) return;
    String app = n.getPackageName();
    try { app = getPackageManager().getApplicationLabel(getPackageManager().getApplicationInfo(app, 0)).toString(); } catch (Exception ignored) { }
    CharSequence title = x.extras.getCharSequence(Notification.EXTRA_TITLE), text = x.extras.getCharSequence(Notification.EXTRA_TEXT);
    Main.live.note(app, String.valueOf(title == null ? "" : title), String.valueOf(text == null ? "" : text));
  }
}
