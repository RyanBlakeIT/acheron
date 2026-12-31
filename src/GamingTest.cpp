#include <QtWidgets>
#include <QTcpServer>
#include <QTcpSocket>
#include "Core/Session.hpp"
#include "Core/Gaming/GamingMode.hpp"
#include "Core/MessageManager.hpp"
#include "Discord/Client.hpp"
#include "Discord/Gateway.hpp"
#include "Storage/AccountRepository.hpp"
#include "UI/MainWindow.hpp"
#include "UI/ChannelList/ChannelTreeView.hpp"
#include "UI/ChannelList/ChannelTreeModel.hpp"
#include "UI/ChannelList/ServerRailView.hpp"
#include "UI/ChannelList/ServerRailModel.hpp"
#include "UI/MemberList/MemberListView.hpp"
#include "UI/VoiceStatusBar.hpp"
#include "UI/ChannelList/ServerHeader.hpp"
#include "UI/Chat/ChatView.hpp"
#include "UI/Chat/ChatLayout.hpp"
#include <QtSql>
#include "UI/FriendActions.hpp"
#include <QDateTimeEdit>
#include <QTextEdit>
#include "UI/Input/MessageInput.hpp"
#include "UI/ScheduledMessages/ScheduleTime.hpp"
#include <QListView>
#include "UI/Forum/ForumBrowser.hpp"
#include "UI/Forum/ForumPostModel.hpp"
#include <QListWidget>
#include <QToolButton>
#include "UI/GuildSettings/ChannelPermissionsPopup.hpp"
#include "UI/Requests/RequestsPage.hpp"
#include "UI/Dialogs/UserProfilePopup.hpp"
#include "Core/RelationshipManager.hpp"
#include <QLoggingCategory>
#include <QSystemTrayIcon>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <tuple>
#include <QMenuBar>
#include <QScreen>
#include <QCheckBox>
#include <QMenu>
#ifdef ACHERON_HAVE_VIDEO
#include "UI/Call/CallView.hpp"
#include "UI/Call/CallParticipantList.hpp"
#include "UI/Video/VideoSurface.hpp"
#endif
#include "Core/Audio/VoiceManager.hpp"
#include "UI/Chat/ChatModel.hpp"
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <thread>
using namespace Acheron;
using namespace Acheron::Core;
static QFile logFile("log" + qEnvironmentVariable("COPY") + ".txt");
static void say(const QString &t) { logFile.write(t.toUtf8() + "\n"); logFile.flush(); }
static void wait(int ms) { QEventLoop l; QTimer::singleShot(ms, &l, &QEventLoop::quit); l.exec(); }
static QByteArray restMessages() { QJsonArray a; for (int i = 30; i > 0; i--) a.append(QJsonObject{{"id",QString::number(6000000000000ll + i)},{"channel_id","111"},{"author",QJsonObject{{"id","2"},{"username","Ann"},{"global_name","Ann"},{"avatar",QJsonValue::Null}}},{"content",QString("From the server %1").arg(i)},{"timestamp","2026-12-28T01:00:00Z"},{"edited_timestamp",QJsonValue::Null},{"type",0},{"flags",0},{"embeds",QJsonArray()},{"attachments",QJsonArray()},{"mentions",QJsonArray()},{"mention_roles",QJsonArray()},{"mention_everyone",false},{"pinned",false},{"tts",false}}); return QJsonDocument(a).toJson(QJsonDocument::Compact); }
static void serve() { auto *srv = new QTcpServer(qApp); srv->listen(QHostAddress::LocalHost, 18080); QObject::connect(srv, &QTcpServer::newConnection, [srv] { while (auto *c = srv->nextPendingConnection()) QObject::connect(c, &QTcpSocket::readyRead, c, [c] { QByteArray q = c->readAll(); QByteArray first = q.left(q.indexOf('\r')); if (!first.startsWith("GET")) say("   http " + first.left(90) + "  " + q.mid(q.indexOf("\r\n\r\n") + 4)); bool m = first.contains("/channels/111/messages"); static int greets = 0; const bool greet = first.contains("/greet"); if (greet) greets++; const bool ok = (first.startsWith("PUT") && first.contains("/relationships/61") && !q.contains("confirm_stranger")) ? false : first.contains("/threads/search") || (first.contains("/scheduled-messages") && !q.contains("toomany")) || ((first.contains("/channels") || first.contains("/relationships")) && !first.startsWith("GET") && !q.contains("fail")) || m || (greet && greets == 1); const bool search = first.contains("/threads/search"); const bool sched = first.startsWith("GET /users/@me/scheduled-messages"); QByteArray body = m ? restMessages() : sched ? QByteArray(R"([{"scheduled_message_id":"9002","send_at_timestamp":"2027-01-05T14:00:00.000000+00:00","state":0,"attachment_uploads":[{}],"create_args":{"channel_id":"900","content":"hi Ann","flags":4096}},{"scheduled_message_id":"9001","send_at_timestamp":"2027-01-04T14:00:00.000000+00:00","state":0,"attachment_uploads":[],"create_args":{"channel_id":"111","content":"good morning","flags":0}},{"scheduled_message_id":"9003","send_at_timestamp":"2027-01-06T14:00:00.000000+00:00","state":4,"attachment_uploads":[],"create_args":{"channel_id":"4040","content":"gone","flags":0}}])") : (first.contains("/relationships/61") && !q.contains("confirm_stranger")) ? QByteArray(R"({"message":"You must confirm the friend request to add this user.","code":80013})") : q.contains("toomany") ? QByteArray(R"({"message":"Too many","code":640003})") : search ? QByteArray(R"({"has_more":false,"threads":[{"id":"7000","type":11,"guild_id":"100","parent_id":"150","owner_id":"2","name":"Bug post","applied_tags":["1"],"message_count":3,"last_message_id":"7001","thread_metadata":{"archived":false,"locked":false,"auto_archive_duration":1440,"archive_timestamp":"2026-12-29T01:00:00Z"}},{"id":"7100","type":11,"guild_id":"100","parent_id":"150","owner_id":"1000","name":"Old post","applied_tags":[],"message_count":1,"last_message_id":"7101","thread_metadata":{"archived":true,"locked":false,"auto_archive_duration":1440,"archive_timestamp":"2026-12-01T01:00:00Z"}}],"first_messages":[]})") : QByteArray("{}"); c->write("HTTP/1.1 " + QByteArray(ok ? "200 OK" : "404 Not Found") + "\r\nContent-Type: application/json\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body); c->disconnectFromHost(); }); }); }
static AccountInfo acc() { AccountInfo a; a.id = 1000; a.username = "me"; a.displayName = "Me"; a.token = "x"; a.gatewayUrl = "wss://127.0.0.1:1/"; a.restUrl = "http://127.0.0.1:18080"; a.cdnUrl = "http://127.0.0.1:1"; return a; }
void gamingTestPrepare() { logFile.open(QIODevice::WriteOnly); Storage::AccountRepository().saveAccount(acc());
 QSettings s; s.setValue("general/close_to_tray", true); }
static QJsonObject ch(int id, int type, const char *name, int parent = 0) { QJsonObject o{{"id",QString::number(id)},{"type",type},{"name",name},{"position",id},{"last_message_id",QJsonValue::Null},{"permission_overwrites",QJsonArray()}}; o["parent_id"] = parent ? QJsonValue(QString::number(parent)) : QJsonValue(QJsonValue::Null); return o; }
static QJsonObject user(int id, const char *n) { return {{"id",QString::number(id)},{"username",n},{"global_name",n},{"avatar",QJsonValue::Null},{"discriminator","0"}}; }
static QJsonObject guild(int id, const char *name, QJsonArray channels) {
 QJsonObject role{{"id",QString::number(id)},{"name","@everyone"},{"permissions","1071698660929"},{"position",0},{"color",0},{"hoist",false},{"managed",false},{"mentionable",false}};
 return {{"id",QString::number(id)},{"properties",QJsonObject{{"id",QString::number(id)},{"name",name},{"icon",QJsonValue::Null},{"owner_id",id == 100 ? "1000" : "77"},{"features",QJsonArray()}}},{"channels",channels},{"threads",QJsonArray()},{"roles",QJsonArray{role}},{"emojis",QJsonArray()},{"members",QJsonArray()},{"joined_at","2024-01-01T00:00:00Z"}}; }
static QString tree(QTreeView *t, const QModelIndex &p, int d = 0) { QString s; for (int i = 0; i < t->model()->rowCount(p); i++) { auto x = t->model()->index(i, 0, p); s += QString(d * 2, ' ') + x.data().toString() + (t->isExpanded(x) ? "/" : "") + " | "; s += tree(t, x, d + 1); } return s; }
void gamingTestRun(Session &session, UI::MainWindow &w) {
 auto *tree1 = w.findChild<UI::ChannelTreeView *>(); auto *chat = w.findChild<UI::ChatModel *>(); auto *mode = w.findChild<GamingMode *>(); auto *splitter = w.findChildren<QSplitter *>().first(); auto *members = w.findChild<UI::MemberListView *>(); auto *vbar = w.findChild<UI::VoiceStatusBar *>();
 auto state = [&](const QString &n) { PROCESS_MEMORY_COUNTERS_EX m{}; m.cb = sizeof m; GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&m, sizeof m);
  wchar_t cls[99]{}; GetClassNameW(GetForegroundWindow(), cls, 99); QStringList sz; for (int v : splitter->sizes()) sz << QString::number(v);
  say(QString("[%1] on=%2 geo=%3,%4 %5x%6 state=%7 visible=%8 fg=%9").arg(n).arg(mode->isOn()).arg(w.x()).arg(w.y()).arg(w.width()).arg(w.height()).arg(int(w.windowState())).arg(w.isVisible()).arg(QString::fromWCharArray(cls)));
  say(QString("   split=%1 members=%2 center=%3 vbar=%4 chatChannel=%5 chatRows=%6 ws=%7K private=%8K").arg(sz.join(",")).arg(members->isVisible()).arg(splitter->widget(1)->isVisible()).arg(vbar->isVisible()).arg(quint64(chat->getActiveChannelId())).arg(chat->rowCount()).arg(m.WorkingSetSize / 1024).arg(m.PrivateUsage / 1024));
  say("   tree: " + tree(tree1, tree1->rootIndex()));
  w.grab().save("shot_" + n + ".png"); };
 serve(); session.getImageManager()->setAccountProxy(1000, {}); session.startInstance(acc()); wait(300);
 ClientInstance *inst = session.client(1000); auto *gw = inst->discord()->findChild<Discord::Gateway *>();
 QJsonObject ready{{"user",user(1000,"Me")},{"session_id","sess"},{"resume_gateway_url",""},{"user_settings_proto",""},{"notes",QJsonObject()},{"relationships",QJsonArray()},{"users",QJsonArray{user(2,"Ann"),user(3,"Bob")}},
  {"private_channels",QJsonArray{QJsonObject{{"id","900"},{"type",1},{"recipient_ids",QJsonArray{"2"}},{"last_message_id",QJsonValue::Null}}}},
  {"guilds",QJsonArray{guild(100,"First",{ch(110,4,"Talk"),ch(111,0,"general",110),ch(112,2,"Lounge",110),ch(113,2,"Meeting & more",110),ch(114,13,"Stage"),ch(120,4,"Only text"),ch(121,0,"notes",120)}),guild(200,"Second",{ch(210,0,"hello"),ch(211,2,"Voice B")})}},
  {"merged_members",QJsonArray{QJsonArray{QJsonObject{{"user_id","1000"},{"roles",QJsonArray()},{"joined_at","2024-01-01T00:00:00Z"},{"deaf",false},{"mute",false},{"flags",0}}},QJsonArray{QJsonObject{{"user_id","1000"},{"roles",QJsonArray()},{"joined_at","2024-01-01T00:00:00Z"},{"deaf",false},{"mute",false},{"flags",0}}}}}};
 emit gw->connected(); emit gw->gatewayReady(Discord::Ready::fromJson(ready)); wait(300);
 auto vs = [&](int uid, QJsonValue chan, const char *sess) { emit gw->gatewayVoiceStateUpdate(Discord::VoiceState::fromJson({{"guild_id","100"},{"channel_id",chan},{"user_id",QString::number(uid)},{"session_id",sess},{"deaf",false},{"mute",false},{"self_deaf",false},{"self_mute",false},{"self_video",false},{"suppress",false}})); };
 vs(2, "112", "a"); vs(3, "112", "b"); wait(200);
 auto *rail = w.findChild<UI::ServerRailView *>(); emit rail->guildClicked(1000, 100); wait(500);
 std::function<QModelIndex(const QModelIndex &, const QString &)> find = [&](const QModelIndex &p, const QString &n) -> QModelIndex { for (int i = 0; i < tree1->model()->rowCount(p); i++) { auto x = tree1->model()->index(i, 0, p); if (x.data().toString() == n) return x; auto y = find(x, n); if (y.isValid()) return y; } return {}; };
 tree1->setCurrentIndex(find(tree1->rootIndex(), "general")); wait(300);
 auto message = [&](int i) { emit gw->gatewayMessageCreate(Discord::Message::fromJson({{"id",QString::number(5000000000000ll + i)},{"channel_id","111"},{"guild_id","100"},{"author",user(2,"Ann")},{"content",QString("Message %1 ").arg(i).repeated(40)},{"timestamp","2026-12-28T00:00:00Z"},{"edited_timestamp",QJsonValue::Null},{"type",0},{"flags",0},{"embeds",QJsonArray()},{"attachments",QJsonArray()},{"mentions",QJsonArray()},{"mention_roles",QJsonArray()},{"mention_everyone",false},{"pinned",false},{"tts",false}})); };
 Q_UNUSED(state); Q_UNUSED(message); Q_UNUSED(splitter); Q_UNUSED(members); Q_UNUSED(vbar); Q_UNUSED(chat); Q_UNUSED(mode);
 w.resize(1000, 640); w.move(40, 40); wait(500);
 auto db = [&](const QString &n) { for (const QString &c : QSqlDatabase::connectionNames()) { if (c == "Acheron_VoiceHistory") continue; QSqlDatabase d = QSqlDatabase::database(c, false); QSqlQuery q(d); QString rows = "-", ok; if (q.exec("SELECT COUNT(*) FROM messages") && q.next()) rows = q.value(0).toString(); if (q.exec("PRAGMA integrity_check") && q.next()) ok = q.value(0).toString(); say(n + ": " + QFileInfo(d.databaseName()).fileName() + " messages=" + rows + " " + ok); } };
 if (true) {
 Q_UNUSED(db);
 auto shoot = [&](const QString &n) { wait(300); QPixmap all = w.grab(); if (auto *d = QApplication::activeModalWidget()) { all = d->grab(); } all.save("shot_" + n + ".png"); };
 auto pick = [&](QWidget *view, const QPoint &pos, const QString &n, const QString &wanted) { QTimer::singleShot(300, [&, n, wanted] { auto *m = qobject_cast<QMenu *>(QApplication::activePopupWidget()); if (!m) { say("[" + n + "] no menu"); return; } QStringList t; for (QAction *a : m->actions()) t << (a->isSeparator() ? "--" : a->text()); say("[" + n + "] menu: " + t.join(" | ")); m->grab().save("shot_menu-" + n + ".png"); for (QAction *a : m->actions()) if (a->text() == wanted) { m->close(); a->trigger(); return; } m->close(); }); QContextMenuEvent e(QContextMenuEvent::Mouse, pos, view->mapToGlobal(pos)); QApplication::sendEvent(view, &e); wait(400); };
 auto onTree = [&](const QString &row, const QString &wanted) { auto x = find(tree1->rootIndex(), row); if (!x.isValid()) { say("no row " + row); return; } tree1->scrollTo(x); pick(tree1->viewport(), tree1->visualRect(x).center(), row, wanted); };
 auto dialog = [&]() -> QWidget * { auto *d = QApplication::activeModalWidget(); if (!d) say("no dialog"); return d; };
 auto press = [&](const QString &text) { auto *d = dialog(); if (!d) return; for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == text) { say(QString("   press '%1' enabled=%2").arg(text).arg(b->isEnabled())); b->click(); wait(700); if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("   error box: " + box->text()); box->accept(); wait(100); } return; } say("no button " + text); };
 auto types = [&] { auto *d = dialog(); if (!d) return; auto *c = d->findChild<QComboBox *>(); QStringList t; for (int i = 0; c && i < c->count(); i++) t << c->itemText(i); say("   choices: " + t.join(",")); };
 auto name = [&](const QString &t) { if (auto *d = dialog()) d->findChild<QLineEdit *>()->setText(t); };
 auto rel = [&](int uid, const char *n, int type) { emit inst->discord()->relationshipAdded(Discord::Relationship::fromJson({{"id",QString::number(uid)},{"type",type},{"nickname",QJsonValue::Null},{"user",user(uid,n)},{"since","2026-12-29T01:00:00Z"}})); wait(200); };

 Q_UNUSED(rel); Q_UNUSED(types); Q_UNUSED(name);
 w.setWindowFlag(Qt::WindowStaysOnTopHint); w.show(); w.raise(); w.activateWindow(); wait(500);
 auto list = [&](const QString &n) { say("[" + n + "] " + tree(tree1, tree1->rootIndex())); };
 // frac: where on the row
 auto at = [&](const QString &row, double frac) { auto x = find(tree1->rootIndex(), row); if (!x.isValid()) say("no row " + row); QRect r = tree1->visualRect(x); return tree1->viewport()->mapToGlobal(QPoint(r.left() + 40, r.top() + int(r.height() * frac))); };
 auto drag = [&](const QString &n, const QString &a, const QString &b, double frac) { say("[" + n + "] " + a + " -> " + b); const QPoint p = at(a, 0.5), q = at(b, frac); bool over = false;
  std::thread t([&] { SetCursorPos(p.x(), p.y()); Sleep(100); mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0); Sleep(100); for (int i = 1; i <= 10; i++) { SetCursorPos(p.x() + (q.x() - p.x()) * i / 10, p.y() + (q.y() - p.y()) * i / 10); Sleep(40); } SetCursorPos(q.x() + 1, q.y()); Sleep(700); mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0); Sleep(200); over = true; });
  QTimer::singleShot(1000, &w, [&, n] { w.screen()->grabWindow(0, w.x(), w.y(), 500, 500).save("shot_" + n + ".png"); });
  wait(1700); t.join(); wait(400); say(QString("   current=%1").arg(tree1->currentIndex().data().toString())); };
 auto update = [&](QJsonObject c, int position) { c["position"] = position; c["guild_id"] = "100"; emit gw->gatewayChannelUpdate(Discord::ChannelUpdate::fromJson(c)); wait(200); };
 QModelIndex first; for (int i = 0; i < rail->model()->rowCount(); i++) if (rail->model()->index(i, 0).data(UI::ServerRailModel::IdRole).toULongLong() == 100) first = rail->model()->index(i, 0);
 list("start");
 drag("off-drag", "Only text", "Talk", 0.1);
 list("off"); drag("open-again", "Only text", "Only text", 0.5);
 onTree("Talk", ""); pick(rail->viewport(), rail->visualRect(first).center(), "server", "Drag to Rearrange Channels");
 pick(rail->viewport(), rail->visualRect(first).center(), "server-again", "");
 say("setting now " + QSettings().value("ui/drag_channels").toString()); qApp->setProperty("forceDrag", true);
 drag("click-category", "Talk", "Talk", 0.5); list("collapsed"); drag("click-category-2", "Talk", "Talk", 0.5); list("expanded");
 drag("click-channel", "notes", "notes", 0.5);
 drag("category-up", "Only text", "Talk", 0.1); update(ch(120,4,"Only text"), 110); update(ch(110,4,"Talk"), 120); list("category-moved");
 drag("category-down", "Only text", "Meeting & more", 0.9);
 drag("voice-down", "Lounge", "Meeting & more", 0.9);
 drag("voice-out", "Lounge", "Stage", 0.1);
 drag("text-to-other", "notes", "general", 0.1); update(ch(121,0,"notes",110), 111); update(ch(111,0,"general",110), 112); list("text-moved");
 drag("text-to-empty", "notes", "Only text", 0.5);
 drag("same-place", "general", "notes", 0.9);
 { auto locked = ch(121,0,"notes",110); locked["permission_overwrites"] = QJsonArray{QJsonObject{{"id","100"},{"type",0},{"allow","0"},{"deny","1024"}}}; update(locked, 111); }
 QTimer::singleShot(2100, &w, [&] { if (auto *b = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("   asks: " + b->text()); b->grab().save("shot_asks.png"); for (auto *x : b->findChildren<QPushButton *>()) { say("   button " + x->text()); } for (auto *x : b->findChildren<QPushButton *>()) if (x->text().startsWith("Use")) { x->click(); return; } b->reject(); } else say("   doesn't ask"); });
 drag("asks-permissions", "notes", "Only text", 0.5); wait(800);
 say("done"); return;
 }
 say("done"); }
