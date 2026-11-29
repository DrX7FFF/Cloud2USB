#include "mail.h"
#include "settings.h"
#include <NetworkClientSecure.h>
#include <mutex>

struct Imap {
  NetworkClientSecure c;
  Print *log;
  int n = 0;

  String line() {
    String l = c.readStringUntil('\n');
    if (log) log->print("< " + l + "\n");
    return l;
  }

  // Réponse jusqu'à la ligne d'état, "" si refusée ou coupée
  String send(const String &cmd, const String &shown = "") {
    String tag = "a" + String(++n), all;
    c.print(tag + " " + cmd + "\r\n");
    if (log) log->print("\n> " + tag + " " + (shown.length() ? shown : cmd) + "\n");
    for (String l = line(); l.length(); l = line()) {
      if (l.startsWith(tag + " ")) return l.startsWith(tag + " OK") ? all + " " : "";
      all += l + "\n";
    }
    return "";
  }

  // Connexion et boîte de réception ouverte ; renvoie la réponse de SELECT, ou ""
  String open() {
    c.setInsecure();
    c.setTimeout(10000);
    if (log) log->print("\n===== IMAP " + settings.imap + "\n");
    if (!c.connect(settings.imap.c_str(), 993) || !line().startsWith("* OK")) return "";
    if (send("LOGIN \"" + settings.mailUser + "\" \"" + settings.mailPass + "\"", "LOGIN \"" + settings.mailUser + "\" ***").isEmpty()) return "";
    return send("SELECT INBOX");
  }

  ~Imap() {
    if (c.connected()) send("LOGOUT");
  }
};

uint32_t mailNext(Print *log) {
  Imap m{{}, log};
  String r = m.open();
  int i = r.indexOf("[UIDNEXT ");
  return i < 0 ? 0 : r.substring(i + 9).toInt();
}

String mailCode(uint32_t from, Print *log) {
  Imap m{{}, log};
  if (m.open().isEmpty()) return "";
  String r = m.send("UID SEARCH UID " + String(from) + ":* SUBJECT \"is your code\"");
  int i = r.indexOf("* SEARCH");
  if (i < 0) return "";
  uint32_t uid = 0;
  for (int j = i + 8; j < (int)r.length() && r[j] != '\n'; j++)
    if (isdigit(r[j]) && !isdigit(r[j - 1])) uid = std::max(uid, (uint32_t)r.substring(j).toInt());
  if (uid < from) return "";  // « from:* » renvoie le dernier e-mail même plus ancien
  r = m.send("UID FETCH " + String(uid) + " (BODY.PEEK[HEADER.FIELDS (SUBJECT)])");
  i = r.indexOf(" is your code");
  if (i < 6) return "";
  String c = r.substring(i - 6, i);
  for (char d : c)
    if (!isdigit(d)) return "";
  return c;
}

static std::mutex mtx;
static bool running;
static String status;

static void check(void *) {
  String r = mailNext(nullptr) ? "connexion réussie" : "échec (serveur, adresse ou mot de passe, IMAP activé ?)";
  {
    std::lock_guard<std::mutex> l(mtx);
    status = "Boîte mail : " + r;
    running = false;
  }
  vTaskDelete(nullptr);
}

void mailCheckStart() {
  std::lock_guard<std::mutex> l(mtx);
  if (running) return;
  running = true;
  status = "Vérification de la boîte mail…";
  xTaskCreate(check, "mail", 12288, nullptr, 1, nullptr);
}

bool mailCheckRunning() {
  std::lock_guard<std::mutex> l(mtx);
  return running;
}

String mailCheckStatus() {
  std::lock_guard<std::mutex> l(mtx);
  return status;
}
