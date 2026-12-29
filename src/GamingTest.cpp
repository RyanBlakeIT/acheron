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
 emit rail->accountHomeClicked(1000); wait(500); auto *lounge = w.findChild<UI::RequestsPage *>(); tree1->setCurrentIndex(find(tree1->rootIndex(), "Requests")); wait(400);
 auto page = [&](const QString &n) { QStringList t; for (auto *l : lounge->findChildren<QLabel *>()) if (l->isVisible()) t << l->text(); QStringList b; for (auto *x : lounge->findChildren<QPushButton *>()) if (x->isVisible()) b << x->text() + (x->isEnabled() ? "" : " (off)"); say("[" + n + "] " + t.join(" / ") + "  buttons: " + b.join(", ")); w.grab().save("shot_" + n + ".png"); };
 auto accept = [&](int nth) { int n = 0; for (auto *x : lounge->findChildren<QPushButton *>()) if (x->text() == "Accept" && x->isVisible() && n++ == nth) { x->click(); break; } wait(800); auto *d = QApplication::activeModalWidget(); QStringList t; if (d) for (auto *l : d->findChildren<QLabel *>()) t << l->text(); say("   asked: " + (d ? t.join(" / ") : QString("no"))); };
 rel(61, "Asker", 3); page("1-one"); accept(0); shoot("stranger"); press("Cancel"); page("2-cancelled"); accept(0); press("Accept"); page("3-accepted"); rel(61, "Asker", 1); page("4-friends"); rel(62, "Known", 3); accept(0); page("5-known"); rel(61, "Asker", 3);
 emit gw->gatewayVoiceStateUpdate(Discord::VoiceState::fromJson({{"guild_id","100"},{"channel_id","112"},{"user_id","2"},{"session_id","a"},{"deaf",false},{"mute",false},{"self_deaf",false},{"self_mute",false},{"self_video",false},{"suppress",false}}));
 { QMenu m; UI::FriendActions::addUserActions(&m, &w, inst, Snowflake(61)); for (QAction *a : m.actions()) say("   menu: " + a->text()); m.actions().first()->trigger(); wait(800); } press("Accept");
 say("done"); return;
 }
 if (true) {
 Q_UNUSED(db);
 auto shoot = [&](const QString &n) { wait(300); QPixmap all = w.grab(); if (auto *d = QApplication::activeModalWidget()) { all = d->grab(); } all.save("shot_" + n + ".png"); };
 auto pick = [&](QWidget *view, const QPoint &pos, const QString &n, const QString &wanted) { QTimer::singleShot(300, [&, n, wanted] { auto *m = qobject_cast<QMenu *>(QApplication::activePopupWidget()); if (!m) { say("[" + n + "] no menu"); return; } QStringList t; for (QAction *a : m->actions()) t << (a->isSeparator() ? "--" : a->text()); say("[" + n + "] menu: " + t.join(" | ")); m->grab().save("shot_menu-" + n + ".png"); for (QAction *a : m->actions()) if (a->text() == wanted) { m->close(); a->trigger(); return; } m->close(); }); QContextMenuEvent e(QContextMenuEvent::Mouse, pos, view->mapToGlobal(pos)); QApplication::sendEvent(view, &e); wait(400); };
 auto onTree = [&](const QString &row, const QString &wanted) { auto x = find(tree1->rootIndex(), row); if (!x.isValid()) { say("no row " + row); return; } tree1->scrollTo(x); pick(tree1->viewport(), tree1->visualRect(x).center(), row, wanted); };
 auto dialog = [&]() -> QWidget * { auto *d = QApplication::activeModalWidget(); if (!d) say("no dialog"); return d; };
 auto press = [&](const QString &text) { auto *d = dialog(); if (!d) return; for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == text) { say(QString("   press '%1' enabled=%2").arg(text).arg(b->isEnabled())); b->click(); wait(700); if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("   error box: " + box->text()); box->accept(); wait(100); } return; } say("no button " + text); };
 auto types = [&] { auto *d = dialog(); if (!d) return; auto *c = d->findChild<QComboBox *>(); QStringList t; for (int i = 0; c && i < c->count(); i++) t << c->itemText(i); say("   choices: " + t.join(",")); };
 auto name = [&](const QString &t) { if (auto *d = dialog()) d->findChild<QLineEdit *>()->setText(t); };
 auto chan = [&](QJsonObject o) { o["guild_id"] = "100"; return o; };
 auto forum = [&](QJsonArray tags, int flags) { auto f = chan(ch(150, 15, "help", 110)); f["available_tags"] = tags; f["flags"] = flags; return f; };
 const QJsonObject bug{{"id","1"},{"name","Bug"},{"moderated",false},{"emoji_id",QJsonValue::Null},{"emoji_name",QString(QChar(0x2764))}}, done{{"id","2"},{"name","Done"},{"moderated",true},{"emoji_id",QJsonValue::Null},{"emoji_name",QJsonValue::Null}}, own{{"id","3"},{"name","Own"},{"moderated",false},{"emoji_id","999"},{"emoji_name",QJsonValue::Null}};
 emit gw->gatewayChannelCreate(Discord::ChannelCreate::fromJson(forum({bug, done, own}, 128))); wait(300); say("   tree: " + tree(tree1, tree1->rootIndex()));
 tree1->setCurrentIndex(find(tree1->rootIndex(), "help")); wait(1200); auto *browser = w.findChild<UI::ForumBrowser *>(); auto *posts = browser->findChild<QListView *>();
 auto listPosts = [&] { QStringList t; for (int r = 0; r < posts->model()->rowCount(); r++) { auto x = posts->model()->index(r, 0); QStringList c; for (const auto &chip : x.data(UI::ForumPostModel::TagsRole).value<QList<UI::ForumTagChip>>()) c << chip.name; t << x.data(UI::ForumPostModel::TitleRole).toString() + " [" + c.join(",") + "]"; } say("   posts: " + t.join(" | ")); };
 listPosts(); w.grab().save("shot_forum.png");
 auto tagList = [&] { auto *d = dialog(); if (!d) return; auto *l = d->findChild<QListWidget *>(); QStringList t; for (int i = 0; i < l->count(); i++) t << l->item(i)->text() + (l->item(i)->flags() & Qt::ItemIsUserCheckable ? (l->item(i)->checkState() == Qt::Checked ? " (x)" : " ( )") : ""); say("   list: " + t.join(", ")); };
 auto postMenu = [&](int row, const QString &wanted) { pick(posts->viewport(), posts->visualRect(posts->model()->index(row, 0)).center(), QString("post%1").arg(row), wanted); };
 postMenu(0, "Edit Tags"); tagList(); shoot("post-tags"); if (auto *d = dialog()) { auto *l = d->findChild<QListWidget *>(); l->item(1)->setCheckState(Qt::Checked); l->item(0)->setCheckState(Qt::Unchecked); } press("Save");
 emit gw->gatewayThreadUpdate(Discord::ChannelUpdate::fromJson(QJsonObject{{"id","7000"},{"type",11},{"guild_id","100"},{"parent_id","150"},{"owner_id","2"},{"name","Bug post"},{"applied_tags",QJsonArray{"2"}},{"thread_metadata",QJsonObject{{"archived",false},{"locked",false},{"auto_archive_duration",1440},{"archive_timestamp","2026-12-29T01:00:00Z"}}}})); wait(200); listPosts();
 postMenu(1, "Edit Tags"); if (auto *d = dialog()) d->findChild<QListWidget *>()->item(0)->setCheckState(Qt::Checked); press("Save"); postMenu(1, "Edit Tags"); press("Save"); say("   (nothing changed, nothing sent)");
 tree1->setCurrentIndex(find(tree1->rootIndex(), "general")); wait(600);
 auto *input = w.findChild<UI::MessageInput *>(); auto *text = input->findChild<QTextEdit *>(); QToolButton *clock = nullptr; for (auto *b : input->findChildren<QToolButton *>()) if (b->toolTip() == "Schedule message") clock = b;
 say(QString("clock button %1 visible=%2").arg(clock != nullptr).arg(clock && clock->isVisible())); w.grab().save("shot_input.png");
 { const QDateTime base(QDate(2026, 12, 29), QTime(8, 55)); for (int m : {0, -20, 300, 60 * 24 * 5, 60 * 24 * 6}) { QStringList t; for (const auto &x : UI::ScheduleTime::presets(base.addSecs(m * 60))) t << x.toString("ddd MM-dd hh:mm"); say("   presets at " + base.addSecs(m * 60).toString("ddd hh:mm") + ": " + t.join(", ")); } }
 auto schedule = [&](const QString &n, int which) { QTimer::singleShot(300, [&, n, which] { auto *m = qobject_cast<QMenu *>(QApplication::activePopupWidget()); if (!m) { say("no menu " + n); return; } QStringList t; for (QAction *a : m->actions()) t << (a->isSeparator() ? "--" : a->text() + (a->isEnabled() ? "" : " (off)")); say("[" + n + "] " + t.join(" | ")); m->grab().save("shot_menu-" + n + ".png"); QAction *a = m->actions().value(which); m->close(); if (a && a->isEnabled()) a->trigger(); }); clock->click(); wait(900); };
 auto box = [&] { if (auto *b = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("   box: " + b->text()); b->accept(); wait(100); } };
 schedule("empty", 0); text->setPlainText("see you :smile:"); schedule("typed", 0); box(); say("   left in the box: '" + text->toPlainText() + "'"); text->setPlainText("toomany of them"); QTimer::singleShot(900, [&] { box(); }); schedule("limit", 1); wait(500); box(); say("   left in the box: '" + text->toPlainText() + "'");
 text->setPlainText("custom time"); schedule("custom", 3); if (auto *d = QApplication::activeModalWidget()) { auto *e = d->findChild<QDateTimeEdit *>(); if (!e) say("no time field, preset count differs"); else { say("   starts at " + e->dateTime().toString("ddd hh:mm") + " format " + e->displayFormat()); shoot("custom"); auto okay = [&] { for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == "Schedule") return b->isEnabled(); return false; }; e->setDateTime(QDateTime::currentDateTime().addSecs(300)); say(QString("   5 minutes: %1").arg(okay())); e->setDateTime(QDateTime::currentDateTime().addDays(9)); say(QString("   9 days: %1 (%2)").arg(okay()).arg(e->dateTime().toString("MM-dd"))); e->setDateTime(QDateTime::currentDateTime().addDays(2)); press("Schedule"); } } say("   left in the box: '" + text->toPlainText() + "'");
 schedule("list", 5); wait(500); { auto *d = dialog(); auto *l = d->findChild<QListWidget *>(); for (int r = 0; r < l->count(); r++) say("   row: " + l->item(r)->text().replace("\n", " // ")); shoot("scheduled"); auto states = [&] { QStringList t; for (auto *b : d->findChildren<QPushButton *>()) t << b->text() + (b->isEnabled() ? "" : " (off)"); return t.join(", "); }; l->setCurrentRow(2); say("   gone: " + states()); l->setCurrentRow(1); say("   Ann: " + states());
  press("Edit Message"); if (auto *e = QApplication::activeModalWidget()->findChild<QPlainTextEdit *>()) e->setPlainText("hello Ann"); press("Save"); l->setCurrentRow(0); press("Change Time"); shoot("change-time"); if (auto *e = QApplication::activeModalWidget()->findChild<QDateTimeEdit *>()) { say("   from " + e->dateTime().toString("MM-dd hh:mm")); e->setDateTime(QDateTime::currentDateTime().addDays(3)); } press("Schedule"); l->setCurrentRow(0); press("Send Now"); l->setCurrentRow(2); press("Delete"); press("Close"); }
 say("done"); return;
 }
 if (true) {
 Q_UNUSED(db);
 auto shoot = [&](const QString &n) { wait(300); QPixmap all = w.grab(); if (auto *d = QApplication::activeModalWidget()) { all = d->grab(); } all.save("shot_" + n + ".png"); };
 auto pick = [&](QWidget *view, const QPoint &pos, const QString &n, const QString &wanted) { QTimer::singleShot(300, [&, n, wanted] { auto *m = qobject_cast<QMenu *>(QApplication::activePopupWidget()); if (!m) { say("[" + n + "] no menu"); return; } QStringList t; for (QAction *a : m->actions()) t << (a->isSeparator() ? "--" : a->text()); say("[" + n + "] menu: " + t.join(" | ")); m->grab().save("shot_menu-" + n + ".png"); for (QAction *a : m->actions()) if (a->text() == wanted) { m->close(); a->trigger(); return; } m->close(); }); QContextMenuEvent e(QContextMenuEvent::Mouse, pos, view->mapToGlobal(pos)); QApplication::sendEvent(view, &e); wait(400); };
 auto onTree = [&](const QString &row, const QString &wanted) { auto x = find(tree1->rootIndex(), row); if (!x.isValid()) { say("no row " + row); return; } tree1->scrollTo(x); pick(tree1->viewport(), tree1->visualRect(x).center(), row, wanted); };
 auto dialog = [&]() -> QWidget * { auto *d = QApplication::activeModalWidget(); if (!d) say("no dialog"); return d; };
 auto press = [&](const QString &text) { auto *d = dialog(); if (!d) return; for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == text) { say(QString("   press '%1' enabled=%2").arg(text).arg(b->isEnabled())); b->click(); wait(700); if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("   error box: " + box->text()); box->accept(); wait(100); } return; } say("no button " + text); };
 auto types = [&] { auto *d = dialog(); if (!d) return; auto *c = d->findChild<QComboBox *>(); QStringList t; for (int i = 0; c && i < c->count(); i++) t << c->itemText(i); say("   choices: " + t.join(",")); };
 auto name = [&](const QString &t) { if (auto *d = dialog()) d->findChild<QLineEdit *>()->setText(t); };
 auto chan = [&](QJsonObject o) { o["guild_id"] = "100"; return o; };
 auto forum = [&](QJsonArray tags, int flags) { auto f = chan(ch(150, 15, "help", 110)); f["available_tags"] = tags; f["flags"] = flags; return f; };
 const QJsonObject bug{{"id","1"},{"name","Bug"},{"moderated",false},{"emoji_id",QJsonValue::Null},{"emoji_name",QString(QChar(0x2764))}}, done{{"id","2"},{"name","Done"},{"moderated",true},{"emoji_id",QJsonValue::Null},{"emoji_name",QJsonValue::Null}}, own{{"id","3"},{"name","Own"},{"moderated",false},{"emoji_id","999"},{"emoji_name",QJsonValue::Null}};
 emit gw->gatewayChannelCreate(Discord::ChannelCreate::fromJson(forum({bug, done, own}, 128))); wait(300); say("   tree: " + tree(tree1, tree1->rootIndex()));
 tree1->setCurrentIndex(find(tree1->rootIndex(), "help")); wait(1200); auto *browser = w.findChild<UI::ForumBrowser *>(); auto *posts = browser->findChild<QListView *>();
 auto listPosts = [&] { QStringList t; for (int r = 0; r < posts->model()->rowCount(); r++) { auto x = posts->model()->index(r, 0); QStringList c; for (const auto &chip : x.data(UI::ForumPostModel::TagsRole).value<QList<UI::ForumTagChip>>()) c << chip.name; t << x.data(UI::ForumPostModel::TitleRole).toString() + " [" + c.join(",") + "]"; } say("   posts: " + t.join(" | ")); };
 listPosts(); w.grab().save("shot_forum.png");
 auto tagList = [&] { auto *d = dialog(); if (!d) return; auto *l = d->findChild<QListWidget *>(); QStringList t; for (int i = 0; i < l->count(); i++) t << l->item(i)->text() + (l->item(i)->flags() & Qt::ItemIsUserCheckable ? (l->item(i)->checkState() == Qt::Checked ? " (x)" : " ( )") : ""); say("   list: " + t.join(", ")); };
 auto postMenu = [&](int row, const QString &wanted) { pick(posts, posts->viewport()->mapTo(posts, posts->visualRect(posts->model()->index(row, 0)).center()), QString("post%1").arg(row), wanted); };
 postMenu(0, "Edit Tags"); tagList(); shoot("post-tags"); if (auto *d = dialog()) { auto *l = d->findChild<QListWidget *>(); l->item(1)->setCheckState(Qt::Checked); l->item(0)->setCheckState(Qt::Unchecked); } press("Save");
 emit gw->gatewayThreadUpdate(Discord::ChannelUpdate::fromJson(QJsonObject{{"id","7000"},{"type",11},{"guild_id","100"},{"parent_id","150"},{"owner_id","2"},{"name","Bug post"},{"applied_tags",QJsonArray{"2"}},{"thread_metadata",QJsonObject{{"archived",false},{"locked",false},{"auto_archive_duration",1440},{"archive_timestamp","2026-12-29T01:00:00Z"}}}})); wait(200); listPosts();
 postMenu(1, "Edit Tags"); if (auto *d = dialog()) d->findChild<QListWidget *>()->item(0)->setCheckState(Qt::Checked); press("Save"); postMenu(1, "Edit Tags"); press("Save"); say("   (nothing changed, nothing sent)");
 onTree("help", "Edit Tags"); tagList(); shoot("forum-tags"); if (auto *d = dialog()) { auto *l = d->findChild<QListWidget *>(); auto edits = d->findChildren<QLineEdit *>(); QStringList v; for (int r = 0; r < l->count(); r++) { l->setCurrentRow(r); v << edits[0]->text() + "/" + edits[1]->text() + "/" + edits[1]->placeholderText() + "/" + QString::number(d->findChildren<QCheckBox *>()[0]->isChecked()); } say("   values: " + v.join("; ")); }
 auto type = [&](int field, const QString &t) { if (auto *d = dialog()) { auto *e = d->findChildren<QLineEdit *>()[field]; e->selectAll(); e->insert(t); emit e->textEdited(e->text()); } };
 press("Add Tag"); if (auto *d = dialog()) for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == "Save") say(QString("   save without a name: %1").arg(b->isEnabled())); type(0, "New one"); type(1, QString(QChar(0x2705))); if (auto *d = dialog()) { d->findChildren<QCheckBox *>()[0]->click(); d->findChildren<QCheckBox *>()[1]->click(); d->findChild<QListWidget *>()->setCurrentRow(1); } press("Remove"); tagList(); press("Save");
 emit gw->gatewayChannelUpdate(Discord::ChannelUpdate::fromJson(forum({QJsonObject{{"id","1"},{"name","Renamed"},{"moderated",false},{"emoji_id",QJsonValue::Null},{"emoji_name",QJsonValue::Null}}, done, own}, 144))); wait(300); listPosts();
 onTree("help", "Edit Channel"); shoot("edit-forum"); if (auto *d = dialog()) { for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == "Tags...") b->click(); wait(300); } tagList(); if (auto *d = dialog()) say(QString("   required=%1").arg(d->findChildren<QCheckBox *>()[1]->isChecked())); press("Save"); press("Cancel");
 onTree("general", "Edit Permissions"); if (auto *d = dialog()) { for (auto *b : d->findChildren<QToolButton *>()) if (b->accessibleName() == "View Channel: Deny" || b->accessibleName() == "Manage Channel: Allow") b->click(); } shoot("permissions"); press("Cancel");
 say("done"); return;
 }
 if (true) {
 Q_UNUSED(db);
 auto shoot = [&](const QString &n) { wait(300); QPixmap all = w.grab(); if (auto *d = QApplication::activeModalWidget()) { all = d->grab(); } all.save("shot_" + n + ".png"); };
 auto pick = [&](QWidget *view, const QPoint &pos, const QString &n, const QString &wanted) { QTimer::singleShot(300, [&, n, wanted] { auto *m = qobject_cast<QMenu *>(QApplication::activePopupWidget()); if (!m) { say("[" + n + "] no menu"); return; } QStringList t; for (QAction *a : m->actions()) t << (a->isSeparator() ? "--" : a->text()); say("[" + n + "] menu: " + t.join(" | ")); m->grab().save("shot_menu-" + n + ".png"); for (QAction *a : m->actions()) if (a->text() == wanted) { m->close(); a->trigger(); return; } m->close(); }); QContextMenuEvent e(QContextMenuEvent::Mouse, pos, view->mapToGlobal(pos)); QApplication::sendEvent(view, &e); wait(400); };
 auto onTree = [&](const QString &row, const QString &wanted) { auto x = find(tree1->rootIndex(), row); if (!x.isValid()) { say("no row " + row); return; } tree1->scrollTo(x); pick(tree1->viewport(), tree1->visualRect(x).center(), row, wanted); };
 auto dialog = [&]() -> QWidget * { auto *d = QApplication::activeModalWidget(); if (!d) say("no dialog"); return d; };
 auto press = [&](const QString &text) { auto *d = dialog(); if (!d) return; for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == text) { say(QString("   press '%1' enabled=%2").arg(text).arg(b->isEnabled())); b->click(); wait(700); if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("   error box: " + box->text()); box->accept(); wait(100); } return; } say("no button " + text); };
 auto types = [&] { auto *d = dialog(); if (!d) return; auto *c = d->findChild<QComboBox *>(); QStringList t; for (int i = 0; c && i < c->count(); i++) t << c->itemText(i); say("   choices: " + t.join(",")); };
 auto name = [&](const QString &t) { if (auto *d = dialog()) d->findChild<QLineEdit *>()->setText(t); };
 auto chan = [&](QJsonObject o) { o["guild_id"] = "100"; return o; };
 auto ow = [](const char *id, int type, const char *allow, const char *deny) { return QJsonObject{{"id",id},{"type",type},{"allow",allow},{"deny",deny}}; };
 auto update = [&](int id, int type, const char *n, int parent, QJsonArray o) { auto c = chan(ch(id, type, n, parent)); c["permission_overwrites"] = o; emit gw->gatewayChannelUpdate(Discord::ChannelUpdate::fromJson(c)); wait(200); };
 { Discord::GuildRoleCreate e; e.guildId = Snowflake(100); e.role = Discord::Role::fromJson({{"id","500"},{"name","Mods"},{"permissions","0"},{"position",2},{"color",0x33cc66},{"hoist",false},{"managed",false},{"mentionable",false}}); emit gw->gatewayGuildRoleCreate(e); e.role = Discord::Role::fromJson({{"id","501"},{"name","Players"},{"permissions","0"},{"position",1},{"color",0},{"hoist",false},{"managed",false},{"mentionable",false}}); emit gw->gatewayGuildRoleCreate(e); wait(200); }
 update(110, 4, "Talk", 0, {ow("100", 0, "0", "1024"), ow("500", 0, "1024", "0")});
 update(111, 0, "general", 110, {ow("500", 0, "2048", "1125899906842624")});
 auto popup = [&]() -> QWidget * { for (QWidget *x : QApplication::topLevelWidgets()) for (auto *d : x->findChildren<UI::ChannelPermissionsPopup *>()) if (d->isVisible()) return d; for (auto *d : w.findChildren<UI::ChannelPermissionsPopup *>()) if (d->isVisible()) return d; say("no permissions popup"); return nullptr; };
 auto targets = [&] { auto *d = popup(); if (!d) return; auto *l = d->findChild<QListWidget *>(); QStringList t; for (int i = 0; i < l->count(); i++) t << (l->item(i) == l->currentItem() ? "*" : "") + l->item(i)->text(); say("   targets: " + t.join(", ")); };
 auto state = [&](const QString &what) { auto *d = popup(); if (!d) return; QStringList set; int rows = 0, off = 0; for (auto *b : d->findChildren<QToolButton *>()) { if (b->accessibleName().endsWith(": Default")) { rows++; if (!b->isEnabled()) off++; } if (b->isChecked() && !b->accessibleName().endsWith(": Default")) set << b->accessibleName(); } say(QString("   [%1] rows=%2 off=%3 set: %4").arg(what).arg(rows).arg(off).arg(set.join(", "))); };
 auto set = [&](const QString &n) { if (auto *d = popup()) { for (auto *b : d->findChildren<QToolButton *>()) if (b->accessibleName() == n) { b->click(); return; } say("no " + n); } };
 auto go = [&](int row) { if (auto *d = popup()) d->findChild<QListWidget *>()->setCurrentRow(row); };
 auto hit = [&](const QString &text) { if (auto *d = popup()) { for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == text) { say(QString("   hit '%1' enabled=%2").arg(text).arg(b->isEnabled())); b->click(); wait(700); return; } say("no button " + text); } };
 onTree("general", "Edit Permissions"); targets(); state("everyone"); shoot("permissions"); go(1); state("mods"); set("Send Messages and Create Posts: Default"); set("Attach Files: Deny"); go(0); set("View Channel: Deny"); go(1); state("mods after");
 update(111, 0, "general", 110, {ow("500", 0, "2048", "1125899906842624"), ow("501", 0, "64", "0")}); say("   (someone else added Players)"); hit("Save");
 onTree("general", "Edit Channel"); { auto *d = dialog(); for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == "Permissions...") b->click(); wait(400); } targets(); shoot("over-edit");
 hit("Add..."); { auto *d = QApplication::activeModalWidget(); auto *l = d->findChild<QListWidget *>(); QStringList t; for (int i = 0; i < l->count(); i++) t << l->item(i)->text(); say("   can add: " + t.join(", ")); d->findChild<QLineEdit *>()->setText("an"); wait(100); t.clear(); for (int i = 0; i < l->count(); i++) t << l->item(i)->text(); say("   filtered: " + t.join(", ")); shoot("add"); if (l->count()) l->setCurrentRow(l->count() - 1); for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == "Add") b->click(); wait(300); } targets();
 set("View Channel: Allow"); go(1); hit("Remove"); targets(); go(0); { auto *d = popup(); for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == "Remove") say(QString("   everyone removable=%1").arg(b->isEnabled())); } hit("Save"); press("Cancel");
 onTree("general", "Edit Permissions"); hit("Copy from Category"); targets(); state("everyone copied"); go(1); state("mods copied"); hit("Save");
 onTree("general", "Edit Permissions"); hit("Save"); say("   (nothing changed, nothing sent)");
 onTree("Lounge", "Edit Permissions"); state("voice"); shoot("voice"); hit("Cancel"); onTree("Talk", "Edit Permissions"); state("category"); hit("Cancel"); onTree("Stage", "Edit Permissions"); state("stage"); hit("Cancel");
 say("done"); return;
 }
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
 emit rail->accountHomeClicked(1000); wait(500); say("   tree: " + tree(tree1, tree1->rootIndex()));
 auto *lounge = w.findChild<UI::RequestsPage *>(); tree1->setCurrentIndex(find(tree1->rootIndex(), "Requests")); wait(400); say(QString("page visible=%1").arg(lounge->isVisible()));
 auto page = [&](const QString &n) { QStringList t; for (auto *l : lounge->findChildren<QLabel *>()) if (l->isVisible()) t << l->text(); QStringList b; for (auto *x : lounge->findChildren<QPushButton *>()) if (x->isVisible()) b << x->text() + (x->isEnabled() ? "" : " (off)"); say("[" + n + "] " + t.join(" / ") + "  buttons: " + b.join(", ")); w.grab().save("shot_" + n + ".png"); };
 auto *edit = lounge->findChild<QLineEdit *>(); auto sendTo = [&](const QString &t) { edit->setText(t); for (auto *x : lounge->findChildren<QPushButton *>()) if (x->text() == "Send Friend Request") x->click(); wait(700); };
 page("1-empty"); sendTo("@newfriend"); page("2-sent"); sendTo("old.name#0042"); sendTo("failperson"); page("3-failed");
 rel(60, "Pending", 4); rel(61, "Asker", 3); page("4-requests"); emit rail->guildClicked(1000, 100); wait(400);
 onTree("Ann", "Add Friend"); wait(500); if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("   box: " + box->text()); box->accept(); }
 rel(2, "Ann", 4); onTree("Ann", "Cancel Friend Request"); wait(400); rel(2, "Ann", 1); onTree("Ann", "Remove Friend"); wait(300); shoot("remove"); press("Remove Friend"); rel(2, "Ann", 3); onTree("Ann", "");
 rel(2, "Ann", 2); onTree("Ann", "Profile"); wait(700); auto profile = [&](const QString &n) { auto *p = w.findChild<UI::UserProfilePopup *>(); if (!p) { say("no profile"); return; } QStringList b; for (auto *x : p->findChildren<QPushButton *>()) if (x->isVisible()) b << x->text(); say("[" + n + "] profile buttons: " + b.join(", ")); p->grab().save("shot_profile-" + n + ".png"); };
 profile("blocked"); rel(2, "Ann", 0); profile("none"); if (auto *p = w.findChild<UI::UserProfilePopup *>()) for (auto *x : p->findChildren<QPushButton *>()) if (x->text() == "Add Friend") x->click(); wait(500); rel(2, "Ann", 4); profile("sent"); rel(2, "Ann", 1); profile("friend");
 say("done"); return;
 }
 Q_UNUSED(db);
 static int toasts = 0; QLoggingCategory::setFilterRules("qt.qpa.tray*=true"); static QtMessageHandler before = nullptr; before = qInstallMessageHandler([](QtMsgType t, const QMessageLogContext &c, const QString &m) { if (m.contains("showMessage")) { toasts++; say("   qt: " + m.left(160)); } if (before) before(t, c, m); });
 auto dm = [&](qint64 id, const QString &text, const QString &what) { toasts = 0; emit gw->gatewayMessageCreate(Discord::Message::fromJson({{"id",QString::number(id)},{"channel_id","900"},{"author",user(2,"Ann")},{"content",text},{"timestamp","2026-12-29T01:00:00Z"},{"edited_timestamp",QJsonValue::Null},{"type",0},{"flags",0},{"embeds",QJsonArray()},{"attachments",QJsonArray()},{"mentions",QJsonArray()},{"mention_roles",QJsonArray()},{"mention_everyone",false},{"tts",false},{"pinned",false}})); wait(1500); say(QString("%1: %2 toast(s), title '%3'").arg(what).arg(toasts).arg(w.windowTitle())); };
 say(QString("tray available %1, messages %2").arg(QSystemTrayIcon::isSystemTrayAvailable()).arg(QSystemTrayIcon::supportsMessages()));
 dm(8000000000001ll, "hello", "new message"); dm(8000000000001ll, "hello", "same message again"); dm(8000000000002ll, "hello", "another with the same text"); dm(8000000000001ll, "hello", "the first once more"); w.showMinimized(); wait(300); dm(8000000000003ll, "minimized", "minimized"); w.hide(); dm(8000000000004ll, "hidden", "hidden");
 say("done"); return;
 if (true) {
 Q_UNUSED(db);
 auto shoot = [&](const QString &n) { wait(300); QPixmap all = w.grab(); if (auto *d = QApplication::activeModalWidget()) { all = d->grab(); } all.save("shot_" + n + ".png"); };
 auto pick = [&](QWidget *view, const QPoint &pos, const QString &n, const QString &wanted) { QTimer::singleShot(300, [&, n, wanted] { auto *m = qobject_cast<QMenu *>(QApplication::activePopupWidget()); if (!m) { say("[" + n + "] no menu"); return; } QStringList t; for (QAction *a : m->actions()) t << (a->isSeparator() ? "--" : a->text()); say("[" + n + "] menu: " + t.join(" | ")); m->grab().save("shot_menu-" + n + ".png"); for (QAction *a : m->actions()) if (a->text() == wanted) { m->close(); a->trigger(); return; } m->close(); }); QContextMenuEvent e(QContextMenuEvent::Mouse, pos, view->mapToGlobal(pos)); QApplication::sendEvent(view, &e); wait(400); };
 auto onTree = [&](const QString &row, const QString &wanted) { auto x = find(tree1->rootIndex(), row); if (!x.isValid()) { say("no row " + row); return; } tree1->scrollTo(x); pick(tree1->viewport(), tree1->visualRect(x).center(), row, wanted); };
 auto dialog = [&]() -> QWidget * { auto *d = QApplication::activeModalWidget(); if (!d) say("no dialog"); return d; };
 auto press = [&](const QString &text) { auto *d = dialog(); if (!d) return; for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == text) { say(QString("   press '%1' enabled=%2").arg(text).arg(b->isEnabled())); b->click(); wait(700); if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("   error box: " + box->text()); box->accept(); wait(100); } return; } say("no button " + text); };
 auto types = [&] { auto *d = dialog(); if (!d) return; auto *c = d->findChild<QComboBox *>(); QStringList t; for (int i = 0; c && i < c->count(); i++) t << c->itemText(i); say("   choices: " + t.join(",")); };
 auto name = [&](const QString &t) { if (auto *d = dialog()) d->findChild<QLineEdit *>()->setText(t); };
 auto chan = [&](QJsonObject o) { o["guild_id"] = "100"; return o; };
 auto forum = [&](QJsonArray tags, int flags) { auto f = chan(ch(150, 15, "help", 110)); f["available_tags"] = tags; f["flags"] = flags; return f; };
 const QJsonObject bug{{"id","1"},{"name","Bug"},{"moderated",false},{"emoji_id",QJsonValue::Null},{"emoji_name",QString(QChar(0x2764))}}, done{{"id","2"},{"name","Done"},{"moderated",true},{"emoji_id",QJsonValue::Null},{"emoji_name",QJsonValue::Null}}, own{{"id","3"},{"name","Own"},{"moderated",false},{"emoji_id","999"},{"emoji_name",QJsonValue::Null}};
 emit gw->gatewayChannelCreate(Discord::ChannelCreate::fromJson(forum({bug, done, own}, 128))); wait(300); say("   tree: " + tree(tree1, tree1->rootIndex()));
 tree1->setCurrentIndex(find(tree1->rootIndex(), "help")); wait(1200); auto *browser = w.findChild<UI::ForumBrowser *>(); auto *posts = browser->findChild<QListView *>();
 auto listPosts = [&] { QStringList t; for (int r = 0; r < posts->model()->rowCount(); r++) { auto x = posts->model()->index(r, 0); QStringList c; for (const auto &chip : x.data(UI::ForumPostModel::TagsRole).value<QList<UI::ForumTagChip>>()) c << chip.name; t << x.data(UI::ForumPostModel::TitleRole).toString() + " [" + c.join(",") + "]"; } say("   posts: " + t.join(" | ")); };
 listPosts(); w.grab().save("shot_forum.png");
 auto tagList = [&] { auto *d = dialog(); if (!d) return; auto *l = d->findChild<QListWidget *>(); QStringList t; for (int i = 0; i < l->count(); i++) t << l->item(i)->text() + (l->item(i)->flags() & Qt::ItemIsUserCheckable ? (l->item(i)->checkState() == Qt::Checked ? " (x)" : " ( )") : ""); say("   list: " + t.join(", ")); };
 auto postMenu = [&](int row, const QString &wanted) { pick(posts->viewport(), posts->visualRect(posts->model()->index(row, 0)).center(), QString("post%1").arg(row), wanted); };
 postMenu(0, "Edit Tags"); tagList(); shoot("post-tags"); if (auto *d = dialog()) { auto *l = d->findChild<QListWidget *>(); l->item(1)->setCheckState(Qt::Checked); l->item(0)->setCheckState(Qt::Unchecked); } press("Save");
 emit gw->gatewayThreadUpdate(Discord::ChannelUpdate::fromJson(QJsonObject{{"id","7000"},{"type",11},{"guild_id","100"},{"parent_id","150"},{"owner_id","2"},{"name","Bug post"},{"applied_tags",QJsonArray{"2"}},{"thread_metadata",QJsonObject{{"archived",false},{"locked",false},{"auto_archive_duration",1440},{"archive_timestamp","2026-12-29T01:00:00Z"}}}})); wait(200); listPosts();
 postMenu(1, "Edit Tags"); if (auto *d = dialog()) d->findChild<QListWidget *>()->item(0)->setCheckState(Qt::Checked); press("Save"); postMenu(1, "Edit Tags"); press("Save"); say("   (nothing changed, nothing sent)");
 tree1->setCurrentIndex(find(tree1->rootIndex(), "general")); wait(600);
 auto *input = w.findChild<UI::MessageInput *>(); auto *text = input->findChild<QTextEdit *>(); QToolButton *clock = nullptr; for (auto *b : input->findChildren<QToolButton *>()) if (b->toolTip() == "Schedule message") clock = b;
 say(QString("clock button %1 visible=%2").arg(clock != nullptr).arg(clock && clock->isVisible())); w.grab().save("shot_input.png");
 { const QDateTime base(QDate(2026, 12, 29), QTime(8, 55)); for (int m : {0, -20, 300, 60 * 24 * 5, 60 * 24 * 6}) { QStringList t; for (const auto &x : UI::ScheduleTime::presets(base.addSecs(m * 60))) t << x.toString("ddd MM-dd hh:mm"); say("   presets at " + base.addSecs(m * 60).toString("ddd hh:mm") + ": " + t.join(", ")); } }
 auto schedule = [&](const QString &n, int which) { QTimer::singleShot(300, [&, n, which] { auto *m = qobject_cast<QMenu *>(QApplication::activePopupWidget()); if (!m) { say("no menu " + n); return; } QStringList t; for (QAction *a : m->actions()) t << (a->isSeparator() ? "--" : a->text() + (a->isEnabled() ? "" : " (off)")); say("[" + n + "] " + t.join(" | ")); m->grab().save("shot_menu-" + n + ".png"); QAction *a = m->actions().value(which); m->close(); if (a && a->isEnabled()) a->trigger(); }); clock->click(); wait(900); };
 auto box = [&] { if (auto *b = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("   box: " + b->text()); b->accept(); wait(100); } };
 schedule("empty", 0); text->setPlainText("see you :smile:"); schedule("typed", 0); box(); say("   left in the box: '" + text->toPlainText() + "'"); text->setPlainText("toomany of them"); QTimer::singleShot(900, [&] { box(); }); schedule("limit", 1); wait(500); box(); say("   left in the box: '" + text->toPlainText() + "'");
 text->setPlainText("custom time"); schedule("custom", 3); if (auto *d = QApplication::activeModalWidget()) { auto *e = d->findChild<QDateTimeEdit *>(); if (!e) say("no time field, preset count differs"); else { say("   starts at " + e->dateTime().toString("ddd hh:mm") + " format " + e->displayFormat()); shoot("custom"); auto okay = [&] { for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == "Schedule") return b->isEnabled(); return false; }; e->setDateTime(QDateTime::currentDateTime().addSecs(300)); say(QString("   5 minutes: %1").arg(okay())); e->setDateTime(QDateTime::currentDateTime().addDays(9)); say(QString("   9 days: %1 (%2)").arg(okay()).arg(e->dateTime().toString("MM-dd"))); e->setDateTime(QDateTime::currentDateTime().addDays(2)); press("Schedule"); } } say("   left in the box: '" + text->toPlainText() + "'");
 schedule("list", 5); wait(500); { auto *d = dialog(); auto *l = d->findChild<QListWidget *>(); for (int r = 0; r < l->count(); r++) say("   row: " + l->item(r)->text().replace("\n", " // ")); shoot("scheduled"); auto states = [&] { QStringList t; for (auto *b : d->findChildren<QPushButton *>()) t << b->text() + (b->isEnabled() ? "" : " (off)"); return t.join(", "); }; l->setCurrentRow(2); say("   gone: " + states()); l->setCurrentRow(1); say("   Ann: " + states());
  press("Edit Message"); if (auto *e = QApplication::activeModalWidget()->findChild<QPlainTextEdit *>()) e->setPlainText("hello Ann"); press("Save"); l->setCurrentRow(0); press("Change Time"); shoot("change-time"); if (auto *e = QApplication::activeModalWidget()->findChild<QDateTimeEdit *>()) { say("   from " + e->dateTime().toString("MM-dd hh:mm")); e->setDateTime(QDateTime::currentDateTime().addDays(3)); } press("Schedule"); l->setCurrentRow(0); press("Send Now"); l->setCurrentRow(2); press("Delete"); press("Close"); }
 say("done"); return;
 }
 if (true) {
 Q_UNUSED(db);
 auto shoot = [&](const QString &n) { wait(300); QPixmap all = w.grab(); if (auto *d = QApplication::activeModalWidget()) { all = d->grab(); } all.save("shot_" + n + ".png"); };
 auto pick = [&](QWidget *view, const QPoint &pos, const QString &n, const QString &wanted) { QTimer::singleShot(300, [&, n, wanted] { auto *m = qobject_cast<QMenu *>(QApplication::activePopupWidget()); if (!m) { say("[" + n + "] no menu"); return; } QStringList t; for (QAction *a : m->actions()) t << (a->isSeparator() ? "--" : a->text()); say("[" + n + "] menu: " + t.join(" | ")); m->grab().save("shot_menu-" + n + ".png"); for (QAction *a : m->actions()) if (a->text() == wanted) { m->close(); a->trigger(); return; } m->close(); }); QContextMenuEvent e(QContextMenuEvent::Mouse, pos, view->mapToGlobal(pos)); QApplication::sendEvent(view, &e); wait(400); };
 auto onTree = [&](const QString &row, const QString &wanted) { auto x = find(tree1->rootIndex(), row); if (!x.isValid()) { say("no row " + row); return; } tree1->scrollTo(x); pick(tree1->viewport(), tree1->visualRect(x).center(), row, wanted); };
 auto dialog = [&]() -> QWidget * { auto *d = QApplication::activeModalWidget(); if (!d) say("no dialog"); return d; };
 auto press = [&](const QString &text) { auto *d = dialog(); if (!d) return; for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == text) { say(QString("   press '%1' enabled=%2").arg(text).arg(b->isEnabled())); b->click(); wait(700); if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("   error box: " + box->text()); box->accept(); wait(100); } return; } say("no button " + text); };
 auto types = [&] { auto *d = dialog(); if (!d) return; auto *c = d->findChild<QComboBox *>(); QStringList t; for (int i = 0; c && i < c->count(); i++) t << c->itemText(i); say("   choices: " + t.join(",")); };
 auto name = [&](const QString &t) { if (auto *d = dialog()) d->findChild<QLineEdit *>()->setText(t); };
 auto chan = [&](QJsonObject o) { o["guild_id"] = "100"; return o; };
 auto forum = [&](QJsonArray tags, int flags) { auto f = chan(ch(150, 15, "help", 110)); f["available_tags"] = tags; f["flags"] = flags; return f; };
 const QJsonObject bug{{"id","1"},{"name","Bug"},{"moderated",false},{"emoji_id",QJsonValue::Null},{"emoji_name",QString(QChar(0x2764))}}, done{{"id","2"},{"name","Done"},{"moderated",true},{"emoji_id",QJsonValue::Null},{"emoji_name",QJsonValue::Null}}, own{{"id","3"},{"name","Own"},{"moderated",false},{"emoji_id","999"},{"emoji_name",QJsonValue::Null}};
 emit gw->gatewayChannelCreate(Discord::ChannelCreate::fromJson(forum({bug, done, own}, 128))); wait(300); say("   tree: " + tree(tree1, tree1->rootIndex()));
 tree1->setCurrentIndex(find(tree1->rootIndex(), "help")); wait(1200); auto *browser = w.findChild<UI::ForumBrowser *>(); auto *posts = browser->findChild<QListView *>();
 auto listPosts = [&] { QStringList t; for (int r = 0; r < posts->model()->rowCount(); r++) { auto x = posts->model()->index(r, 0); QStringList c; for (const auto &chip : x.data(UI::ForumPostModel::TagsRole).value<QList<UI::ForumTagChip>>()) c << chip.name; t << x.data(UI::ForumPostModel::TitleRole).toString() + " [" + c.join(",") + "]"; } say("   posts: " + t.join(" | ")); };
 listPosts(); w.grab().save("shot_forum.png");
 auto tagList = [&] { auto *d = dialog(); if (!d) return; auto *l = d->findChild<QListWidget *>(); QStringList t; for (int i = 0; i < l->count(); i++) t << l->item(i)->text() + (l->item(i)->flags() & Qt::ItemIsUserCheckable ? (l->item(i)->checkState() == Qt::Checked ? " (x)" : " ( )") : ""); say("   list: " + t.join(", ")); };
 auto postMenu = [&](int row, const QString &wanted) { pick(posts, posts->viewport()->mapTo(posts, posts->visualRect(posts->model()->index(row, 0)).center()), QString("post%1").arg(row), wanted); };
 postMenu(0, "Edit Tags"); tagList(); shoot("post-tags"); if (auto *d = dialog()) { auto *l = d->findChild<QListWidget *>(); l->item(1)->setCheckState(Qt::Checked); l->item(0)->setCheckState(Qt::Unchecked); } press("Save");
 emit gw->gatewayThreadUpdate(Discord::ChannelUpdate::fromJson(QJsonObject{{"id","7000"},{"type",11},{"guild_id","100"},{"parent_id","150"},{"owner_id","2"},{"name","Bug post"},{"applied_tags",QJsonArray{"2"}},{"thread_metadata",QJsonObject{{"archived",false},{"locked",false},{"auto_archive_duration",1440},{"archive_timestamp","2026-12-29T01:00:00Z"}}}})); wait(200); listPosts();
 postMenu(1, "Edit Tags"); if (auto *d = dialog()) d->findChild<QListWidget *>()->item(0)->setCheckState(Qt::Checked); press("Save"); postMenu(1, "Edit Tags"); press("Save"); say("   (nothing changed, nothing sent)");
 onTree("help", "Edit Tags"); tagList(); shoot("forum-tags"); if (auto *d = dialog()) { auto *l = d->findChild<QListWidget *>(); auto edits = d->findChildren<QLineEdit *>(); QStringList v; for (int r = 0; r < l->count(); r++) { l->setCurrentRow(r); v << edits[0]->text() + "/" + edits[1]->text() + "/" + edits[1]->placeholderText() + "/" + QString::number(d->findChildren<QCheckBox *>()[0]->isChecked()); } say("   values: " + v.join("; ")); }
 auto type = [&](int field, const QString &t) { if (auto *d = dialog()) { auto *e = d->findChildren<QLineEdit *>()[field]; e->selectAll(); e->insert(t); emit e->textEdited(e->text()); } };
 press("Add Tag"); if (auto *d = dialog()) for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == "Save") say(QString("   save without a name: %1").arg(b->isEnabled())); type(0, "New one"); type(1, QString(QChar(0x2705))); if (auto *d = dialog()) { d->findChildren<QCheckBox *>()[0]->click(); d->findChildren<QCheckBox *>()[1]->click(); d->findChild<QListWidget *>()->setCurrentRow(1); } press("Remove"); tagList(); press("Save");
 emit gw->gatewayChannelUpdate(Discord::ChannelUpdate::fromJson(forum({QJsonObject{{"id","1"},{"name","Renamed"},{"moderated",false},{"emoji_id",QJsonValue::Null},{"emoji_name",QJsonValue::Null}}, done, own}, 144))); wait(300); listPosts();
 onTree("help", "Edit Channel"); shoot("edit-forum"); if (auto *d = dialog()) { for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == "Tags...") b->click(); wait(300); } tagList(); if (auto *d = dialog()) say(QString("   required=%1").arg(d->findChildren<QCheckBox *>()[1]->isChecked())); press("Save"); press("Cancel");
 onTree("general", "Edit Permissions"); if (auto *d = dialog()) { for (auto *b : d->findChildren<QToolButton *>()) if (b->accessibleName() == "View Channel: Deny" || b->accessibleName() == "Manage Channel: Allow") b->click(); } shoot("permissions"); press("Cancel");
 say("done"); return;
 }
 if (true) {
 Q_UNUSED(db);
 auto shoot = [&](const QString &n) { wait(300); QPixmap all = w.grab(); if (auto *d = QApplication::activeModalWidget()) { all = d->grab(); } all.save("shot_" + n + ".png"); };
 auto pick = [&](QWidget *view, const QPoint &pos, const QString &n, const QString &wanted) { QTimer::singleShot(300, [&, n, wanted] { auto *m = qobject_cast<QMenu *>(QApplication::activePopupWidget()); if (!m) { say("[" + n + "] no menu"); return; } QStringList t; for (QAction *a : m->actions()) t << (a->isSeparator() ? "--" : a->text()); say("[" + n + "] menu: " + t.join(" | ")); m->grab().save("shot_menu-" + n + ".png"); for (QAction *a : m->actions()) if (a->text() == wanted) { m->close(); a->trigger(); return; } m->close(); }); QContextMenuEvent e(QContextMenuEvent::Mouse, pos, view->mapToGlobal(pos)); QApplication::sendEvent(view, &e); wait(400); };
 auto onTree = [&](const QString &row, const QString &wanted) { auto x = find(tree1->rootIndex(), row); if (!x.isValid()) { say("no row " + row); return; } tree1->scrollTo(x); pick(tree1->viewport(), tree1->visualRect(x).center(), row, wanted); };
 auto dialog = [&]() -> QWidget * { auto *d = QApplication::activeModalWidget(); if (!d) say("no dialog"); return d; };
 auto press = [&](const QString &text) { auto *d = dialog(); if (!d) return; for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == text) { say(QString("   press '%1' enabled=%2").arg(text).arg(b->isEnabled())); b->click(); wait(700); if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("   error box: " + box->text()); box->accept(); wait(100); } return; } say("no button " + text); };
 auto types = [&] { auto *d = dialog(); if (!d) return; auto *c = d->findChild<QComboBox *>(); QStringList t; for (int i = 0; c && i < c->count(); i++) t << c->itemText(i); say("   choices: " + t.join(",")); };
 auto name = [&](const QString &t) { if (auto *d = dialog()) d->findChild<QLineEdit *>()->setText(t); };
 auto chan = [&](QJsonObject o) { o["guild_id"] = "100"; return o; };
 auto ow = [](const char *id, int type, const char *allow, const char *deny) { return QJsonObject{{"id",id},{"type",type},{"allow",allow},{"deny",deny}}; };
 auto update = [&](int id, int type, const char *n, int parent, QJsonArray o) { auto c = chan(ch(id, type, n, parent)); c["permission_overwrites"] = o; emit gw->gatewayChannelUpdate(Discord::ChannelUpdate::fromJson(c)); wait(200); };
 { Discord::GuildRoleCreate e; e.guildId = Snowflake(100); e.role = Discord::Role::fromJson({{"id","500"},{"name","Mods"},{"permissions","0"},{"position",2},{"color",0x33cc66},{"hoist",false},{"managed",false},{"mentionable",false}}); emit gw->gatewayGuildRoleCreate(e); e.role = Discord::Role::fromJson({{"id","501"},{"name","Players"},{"permissions","0"},{"position",1},{"color",0},{"hoist",false},{"managed",false},{"mentionable",false}}); emit gw->gatewayGuildRoleCreate(e); wait(200); }
 update(110, 4, "Talk", 0, {ow("100", 0, "0", "1024"), ow("500", 0, "1024", "0")});
 update(111, 0, "general", 110, {ow("500", 0, "2048", "1125899906842624")});
 auto popup = [&]() -> QWidget * { for (QWidget *x : QApplication::topLevelWidgets()) for (auto *d : x->findChildren<UI::ChannelPermissionsPopup *>()) if (d->isVisible()) return d; for (auto *d : w.findChildren<UI::ChannelPermissionsPopup *>()) if (d->isVisible()) return d; say("no permissions popup"); return nullptr; };
 auto targets = [&] { auto *d = popup(); if (!d) return; auto *l = d->findChild<QListWidget *>(); QStringList t; for (int i = 0; i < l->count(); i++) t << (l->item(i) == l->currentItem() ? "*" : "") + l->item(i)->text(); say("   targets: " + t.join(", ")); };
 auto state = [&](const QString &what) { auto *d = popup(); if (!d) return; QStringList set; int rows = 0, off = 0; for (auto *b : d->findChildren<QToolButton *>()) { if (b->accessibleName().endsWith(": Default")) { rows++; if (!b->isEnabled()) off++; } if (b->isChecked() && !b->accessibleName().endsWith(": Default")) set << b->accessibleName(); } say(QString("   [%1] rows=%2 off=%3 set: %4").arg(what).arg(rows).arg(off).arg(set.join(", "))); };
 auto set = [&](const QString &n) { if (auto *d = popup()) { for (auto *b : d->findChildren<QToolButton *>()) if (b->accessibleName() == n) { b->click(); return; } say("no " + n); } };
 auto go = [&](int row) { if (auto *d = popup()) d->findChild<QListWidget *>()->setCurrentRow(row); };
 auto hit = [&](const QString &text) { if (auto *d = popup()) { for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == text) { say(QString("   hit '%1' enabled=%2").arg(text).arg(b->isEnabled())); b->click(); wait(700); return; } say("no button " + text); } };
 onTree("general", "Edit Permissions"); targets(); state("everyone"); shoot("permissions"); go(1); state("mods"); set("Send Messages and Create Posts: Default"); set("Attach Files: Deny"); go(0); set("View Channel: Deny"); go(1); state("mods after");
 update(111, 0, "general", 110, {ow("500", 0, "2048", "1125899906842624"), ow("501", 0, "64", "0")}); say("   (someone else added Players)"); hit("Save");
 onTree("general", "Edit Channel"); { auto *d = dialog(); for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == "Permissions...") b->click(); wait(400); } targets(); shoot("over-edit");
 hit("Add..."); { auto *d = QApplication::activeModalWidget(); auto *l = d->findChild<QListWidget *>(); QStringList t; for (int i = 0; i < l->count(); i++) t << l->item(i)->text(); say("   can add: " + t.join(", ")); d->findChild<QLineEdit *>()->setText("an"); wait(100); t.clear(); for (int i = 0; i < l->count(); i++) t << l->item(i)->text(); say("   filtered: " + t.join(", ")); shoot("add"); if (l->count()) l->setCurrentRow(l->count() - 1); for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == "Add") b->click(); wait(300); } targets();
 set("View Channel: Allow"); go(1); hit("Remove"); targets(); go(0); { auto *d = popup(); for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == "Remove") say(QString("   everyone removable=%1").arg(b->isEnabled())); } hit("Save"); press("Cancel");
 onTree("general", "Edit Permissions"); hit("Copy from Category"); targets(); state("everyone copied"); go(1); state("mods copied"); hit("Save");
 onTree("general", "Edit Permissions"); hit("Save"); say("   (nothing changed, nothing sent)");
 onTree("Lounge", "Edit Permissions"); state("voice"); shoot("voice"); hit("Cancel"); onTree("Talk", "Edit Permissions"); state("category"); hit("Cancel"); onTree("Stage", "Edit Permissions"); state("stage"); hit("Cancel");
 say("done"); return;
 }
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
 emit rail->accountHomeClicked(1000); wait(500); say("   tree: " + tree(tree1, tree1->rootIndex()));
 auto *lounge = w.findChild<UI::RequestsPage *>(); tree1->setCurrentIndex(find(tree1->rootIndex(), "Requests")); wait(400); say(QString("page visible=%1").arg(lounge->isVisible()));
 auto page = [&](const QString &n) { QStringList t; for (auto *l : lounge->findChildren<QLabel *>()) if (l->isVisible()) t << l->text(); QStringList b; for (auto *x : lounge->findChildren<QPushButton *>()) if (x->isVisible()) b << x->text() + (x->isEnabled() ? "" : " (off)"); say("[" + n + "] " + t.join(" / ") + "  buttons: " + b.join(", ")); w.grab().save("shot_" + n + ".png"); };
 auto *edit = lounge->findChild<QLineEdit *>(); auto sendTo = [&](const QString &t) { edit->setText(t); for (auto *x : lounge->findChildren<QPushButton *>()) if (x->text() == "Send Friend Request") x->click(); wait(700); };
 page("1-empty"); sendTo("@newfriend"); page("2-sent"); sendTo("old.name#0042"); sendTo("failperson"); page("3-failed");
 rel(60, "Pending", 4); rel(61, "Asker", 3); page("4-requests"); emit rail->guildClicked(1000, 100); wait(400);
 onTree("Ann", "Add Friend"); wait(500); if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("   box: " + box->text()); box->accept(); }
 rel(2, "Ann", 4); onTree("Ann", "Cancel Friend Request"); wait(400); rel(2, "Ann", 1); onTree("Ann", "Remove Friend"); wait(300); shoot("remove"); press("Remove Friend"); rel(2, "Ann", 3); onTree("Ann", "");
 rel(2, "Ann", 2); onTree("Ann", "Profile"); wait(700); auto profile = [&](const QString &n) { auto *p = w.findChild<UI::UserProfilePopup *>(); if (!p) { say("no profile"); return; } QStringList b; for (auto *x : p->findChildren<QPushButton *>()) if (x->isVisible()) b << x->text(); say("[" + n + "] profile buttons: " + b.join(", ")); p->grab().save("shot_profile-" + n + ".png"); };
 profile("blocked"); rel(2, "Ann", 0); profile("none"); if (auto *p = w.findChild<UI::UserProfilePopup *>()) for (auto *x : p->findChildren<QPushButton *>()) if (x->text() == "Add Friend") x->click(); wait(500); rel(2, "Ann", 4); profile("sent"); rel(2, "Ann", 1); profile("friend");
 say("done"); return;
 }
 Q_UNUSED(db);
 static int toasts = 0; QLoggingCategory::setFilterRules("qt.qpa.tray*=true"); static QtMessageHandler before = nullptr; before = qInstallMessageHandler([](QtMsgType t, const QMessageLogContext &c, const QString &m) { if (m.contains("showMessage")) { toasts++; say("   qt: " + m.left(160)); } if (before) before(t, c, m); });
 auto dm = [&](qint64 id, const QString &text, const QString &what) { toasts = 0; emit gw->gatewayMessageCreate(Discord::Message::fromJson({{"id",QString::number(id)},{"channel_id","900"},{"author",user(2,"Ann")},{"content",text},{"timestamp","2026-12-29T01:00:00Z"},{"edited_timestamp",QJsonValue::Null},{"type",0},{"flags",0},{"embeds",QJsonArray()},{"attachments",QJsonArray()},{"mentions",QJsonArray()},{"mention_roles",QJsonArray()},{"mention_everyone",false},{"tts",false},{"pinned",false}})); wait(1500); say(QString("%1: %2 toast(s), title '%3'").arg(what).arg(toasts).arg(w.windowTitle())); };
 say(QString("tray available %1, messages %2").arg(QSystemTrayIcon::isSystemTrayAvailable()).arg(QSystemTrayIcon::supportsMessages()));
 dm(8000000000001ll, "hello", "new message"); dm(8000000000001ll, "hello", "same message again"); dm(8000000000002ll, "hello", "another with the same text"); dm(8000000000001ll, "hello", "the first once more"); w.showMinimized(); wait(300); dm(8000000000003ll, "minimized", "minimized"); w.hide(); dm(8000000000004ll, "hidden", "hidden");
 say("done"); return;
 Q_UNUSED(db);
 auto shoot = [&](const QString &n) { wait(300); QPixmap all = w.grab(); if (auto *d = QApplication::activeModalWidget()) { all = d->grab(); } all.save("shot_" + n + ".png"); };
 auto pick = [&](QWidget *view, const QPoint &pos, const QString &n, const QString &wanted) { QTimer::singleShot(300, [&, n, wanted] { auto *m = qobject_cast<QMenu *>(QApplication::activePopupWidget()); if (!m) { say("[" + n + "] no menu"); return; } QStringList t; for (QAction *a : m->actions()) t << (a->isSeparator() ? "--" : a->text()); say("[" + n + "] menu: " + t.join(" | ")); m->grab().save("shot_menu-" + n + ".png"); for (QAction *a : m->actions()) if (a->text() == wanted) { m->close(); a->trigger(); return; } m->close(); }); QContextMenuEvent e(QContextMenuEvent::Mouse, pos, view->mapToGlobal(pos)); QApplication::sendEvent(view, &e); wait(400); };
 auto onTree = [&](const QString &row, const QString &wanted) { auto x = find(tree1->rootIndex(), row); if (!x.isValid()) { say("no row " + row); return; } tree1->scrollTo(x); pick(tree1->viewport(), tree1->visualRect(x).center(), row, wanted); };
 auto dialog = [&]() -> QWidget * { auto *d = QApplication::activeModalWidget(); if (!d) say("no dialog"); return d; };
 auto press = [&](const QString &text) { auto *d = dialog(); if (!d) return; for (auto *b : d->findChildren<QPushButton *>()) if (b->text() == text) { say(QString("   press '%1' enabled=%2").arg(text).arg(b->isEnabled())); b->click(); wait(700); if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("   error box: " + box->text()); box->accept(); wait(100); } return; } say("no button " + text); };
 auto types = [&] { auto *d = dialog(); if (!d) return; auto *c = d->findChild<QComboBox *>(); QStringList t; for (int i = 0; c && i < c->count(); i++) t << c->itemText(i); say("   choices: " + t.join(",")); };
 auto name = [&](const QString &t) { if (auto *d = dialog()) d->findChild<QLineEdit *>()->setText(t); };
 auto rows = [&] { say("   tree: " + tree(tree1, tree1->rootIndex())); };
 const auto chan = [&](QJsonObject o) { o["guild_id"] = "100"; return o; };
 rows();
 auto where = [&](const QString &row) { auto x = find(tree1->rootIndex(), row); const QRect r = tree1->visualRect(x); say(QString("   %1 at %2,%3 %4x%5 indexAt=%6 type=%7 viewport=%8x%9").arg(row).arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height()).arg(tree1->indexAt(r.center()).data().toString()).arg(x.data(UI::ChannelTreeModel::TypeRole).toInt()).arg(tree1->viewport()->width()).arg(tree1->viewport()->height())); };
 where("Stage"); where("Lounge"); onTree("Stage", ""); onTree("Stage", "Edit Channel"); if (auto *d = dialog()) { auto *sp = d->findChild<QSpinBox *>(); say(QString("   max=%1").arg(sp->maximum())); shoot("edit-stage"); press("Cancel"); }
 onTree("Lounge", "Edit Channel"); press("Cancel"); where("Stage"); onTree("Stage", "Edit Channel"); press("Cancel"); onTree("Meeting & more", "Edit Channel"); press("Cancel");
 say("done"); return;
 onTree("Talk", "Create Channel"); types(); shoot("create"); press("Create Channel"); name("  new one "); press("Create Channel");
 emit gw->gatewayChannelCreate(Discord::ChannelCreate::fromJson(chan(ch(130, 0, "new-one", 110)))); wait(300); rows();
 onTree("general", "Edit Channel"); shoot("edit-text"); press("Save"); say("   (nothing changed, nothing sent)");
 onTree("general", "Edit Channel"); name("renamed"); if (auto *d = dialog()) { d->findChild<QPlainTextEdit *>()->setPlainText("A topic\nof two lines"); d->findChild<QComboBox *>()->setCurrentIndex(3); } press("Save");
 { auto o = chan(ch(111, 0, "renamed", 110)); o["topic"] = "A topic"; o["rate_limit_per_user"] = 15; emit gw->gatewayChannelUpdate(Discord::ChannelUpdate::fromJson(o)); } wait(300); rows();
 onTree("renamed", "Edit Channel"); if (auto *d = dialog()) say("   topic=" + d->findChild<QPlainTextEdit *>()->toPlainText() + " slow=" + d->findChild<QComboBox *>()->currentText()); press("Cancel");
 onTree("Lounge", "Edit Channel"); shoot("edit-voice"); if (auto *d = dialog()) { auto *sp = d->findChild<QSpinBox *>(); say(QString("   limit=%1 max=%2").arg(sp->text()).arg(sp->maximum())); sp->setValue(5); } press("Save");
 { auto o = chan(ch(112, 2, "Lounge", 110)); o["user_limit"] = 5; emit gw->gatewayChannelUpdate(Discord::ChannelUpdate::fromJson(o)); } wait(300);
 onTree("Lounge", "Edit Channel"); if (auto *d = dialog()) say("   limit=" + d->findChild<QSpinBox *>()->text()); press("Cancel");
 onTree("Stage", "Edit Channel"); press("Cancel");
 onTree("new-one", "Delete Channel"); shoot("delete"); press("Delete Channel"); emit gw->gatewayChannelDelete(Discord::ChannelDelete::fromJson(chan(ch(130, 0, "new-one", 110)))); wait(300); rows();
 onTree("Talk", "Edit Category"); name("fail"); press("Save");
 tree1->setCurrentIndex(find(tree1->rootIndex(), "renamed")); wait(200);
 onTree("Talk", "Delete Category"); shoot("delete-category"); press("Delete Category"); emit gw->gatewayChannelDelete(Discord::ChannelDelete::fromJson(chan(ch(110, 4, "Talk")))); wait(300); rows(); say("   current: " + tree1->currentIndex().data().toString());
 for (auto [id, type, n] : { std::tuple{111, 0, "renamed"}, {112, 2, "Lounge"}, {113, 2, "Meeting & more"} }) emit gw->gatewayChannelUpdate(Discord::ChannelUpdate::fromJson(chan(ch(id, type, n)))); wait(300); rows(); shoot("after");
 for (int r = 0; r < rail->model()->rowCount(); r++) pick(rail->viewport(), rail->visualRect(rail->model()->index(r, 0)).center(), QString("rail%1").arg(r), r + 1 == rail->model()->rowCount() ? "Create Category" : "");
 if (QApplication::activeModalWidget()) { name("cat"); press("Create Category"); }
 emit rail->guildClicked(1000, 200); wait(400); rows(); onTree("hello", ""); emit rail->guildClicked(1000, 100); wait(300);
 say("done"); return;
 Q_UNUSED(db);
 inst->joinVoice(100, 112); wait(100); emit gw->gatewayVoiceStateUpdate(Discord::VoiceState::fromJson({{"guild_id","100"},{"channel_id","112"},{"user_id","1000"},{"session_id","sess"},{"deaf",false},{"mute",false},{"self_deaf",false},{"self_mute",false},{"self_video",false},{"suppress",false}})); wait(200);
 int shot = 0;
 auto look = [&](const QString &n) { wait(500); HWND h = (HWND)w.winId(); RECT wr{}, cr{}; GetWindowRect(h, &wr); GetClientRect(h, &cr); POINT o{0, 0}; ClientToScreen(h, &o); const qreal r = w.devicePixelRatio(); const QPoint q = w.mapToGlobal(QPoint(0, 0)); auto *mb = w.menuBar(); const QRect a = w.screen()->availableGeometry();
  const bool bad = qAbs(q.y() * r - o.y) > 1 || qAbs(q.x() * r - o.x) > 1 || qAbs(w.width() * r - cr.right) > 1 || qAbs(w.height() * r - cr.bottom) > 1 || w.frameGeometry().top() < a.top();
  say(QString("%1[%2] state=%3 dpr=%4 screen=%5x%6 qt=%7,%8 %9x%10").arg(bad ? "BAD " : "").arg(n).arg(int(w.windowState())).arg(r).arg(a.width()).arg(a.height()).arg(q.x()).arg(q.y()).arg(w.width()).arg(w.height()) + QString(" native client=%1,%2 %3x%4 window=%5,%6-%7,%8 frame top=%9 menubar=%10,%11 %12x%13 hint=%14 zoomed=%15").arg(o.x).arg(o.y).arg(cr.right).arg(cr.bottom).arg(wr.left).arg(wr.top).arg(wr.right).arg(wr.bottom).arg(w.frameGeometry().top()).arg(mb->x()).arg(mb->y()).arg(mb->width()).arg(mb->height()).arg(mb->sizeHint().height()).arg(IsZoomed(h)));
  w.screen()->grabWindow(0).save(QString("shot_%1-%2.png").arg(++shot, 2, 10, QChar('0')).arg(n)); };
 auto display = [&](int x, int y) { DEVMODEW d{}; d.dmSize = sizeof d; d.dmPelsWidth = x; d.dmPelsHeight = y; d.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT; say(QString("display %1x%2: %3").arg(x).arg(y).arg(ChangeDisplaySettingsW(&d, 0))); wait(1500); };
 auto forget = [] { QSettings().remove("layout/gamingGeometry"); };
 { DEVMODEW d{}; d.dmSize = sizeof d; QStringList m; for (DWORD i = 0; EnumDisplaySettingsW(nullptr, i, &d); i++) m << QString("%1x%2").arg(d.dmPelsWidth).arg(d.dmPelsHeight); m.removeDuplicates(); say("modes: " + m.join(" ")); }
 forget(); look("normal"); mode->setOn(true); look("gaming-first"); mode->setOn(false); look("back"); mode->setOn(true); look("gaming-again"); mode->setOn(false);
 forget(); w.showMaximized(); look("max"); mode->setOn(true); look("gaming-from-max-first"); mode->setOn(false); look("max-back"); mode->setOn(true); look("gaming-from-max-again"); mode->setOn(false); look("max-back2");
 mode->setOn(true); w.move(300, 0); look("gaming-at-top"); mode->setOn(false); mode->setOn(true); look("gaming-at-top-again"); w.showMaximized(); look("gaming-maximized"); mode->setOn(false); look("max-back3"); mode->setOn(true); look("gaming-was-maximized"); w.showNormal(); look("gaming-normal"); mode->setOn(false);
 w.showNormal(); wait(300); mode->setOn(true); w.move(500, 260); w.resize(260, 480); look("gaming-low"); mode->setOn(false); look("normal-before-display");
 display(1280, 720); look("small-normal"); mode->setOn(true); look("small-gaming"); mode->setOn(false); look("small-back"); w.showMaximized(); look("small-max"); mode->setOn(true); look("small-gaming-from-max");
 display(1920, 1080); look("large-gaming"); display(800, 600); look("smallest-gaming"); mode->setOn(false); look("smallest-back"); mode->setOn(true); look("smallest-gaming-again"); display(1024, 768); look("end");
 say("done"); return;
#ifdef ACHERON_HAVE_VIDEO
 auto live = [&](int uid, const char *sess, bool streaming, bool own = false) { Q_UNUSED(own); emit gw->gatewayVoiceStateUpdate(Discord::VoiceState::fromJson({{"guild_id","100"},{"channel_id","112"},{"user_id",QString::number(uid)},{"session_id",sess},{"deaf",false},{"mute",false},{"self_deaf",false},{"self_mute",false},{"self_video",false},{"self_stream",streaming},{"suppress",false}})); };
 Q_UNUSED(db); inst->joinVoice(100, 112); wait(100); live(1000, "sess", false); wait(200); emit inst->voice()->voiceConnected(); wait(500);
 auto call = [&](const QString &n) { auto *v = w.findChild<UI::CallView *>(); if (!v) { say("[" + n + "] no call view, in voice=" + QString::number(inst->isInVoice())); return; } auto *l = v->findChild<UI::CallParticipantList *>(); QWidget *stage = nullptr; for (QObject *c : v->children()) if (auto *x = qobject_cast<QWidget *>(c); x && x->metaObject()->className() == QByteArray("QWidget")) stage = x;
  QStringList buttons; for (auto *b : v->findChildren<QAbstractButton *>()) if (b->isVisible() && !b->text().isEmpty()) buttons << b->text();
  say(QString("[%1] compact=%2 view=%3x%4 stage=%5 %6x%7 list=%8 %9 wide tiles=%10 buttons: %11").arg(n).arg(v->isCompact()).arg(v->width()).arg(v->height()).arg(stage && stage->isVisible()).arg(stage ? stage->width() : 0).arg(stage ? stage->height() : 0).arg(l->isVisible()).arg(l->width()).arg(stage ? stage->findChildren<UI::VideoSurface *>().size() : -1).arg(buttons.join(", "))); w.grab().save("shot_" + n + ".png"); };
 auto pop = [&] { for (QWidget *x : QApplication::allWidgets()) if (auto *f = qobject_cast<UI::VideoSurface *>(x)) { emit f->customContextMenuRequested({5, 5}); wait(100); for (QMenu *m : w.findChildren<QMenu *>()) for (QAction *a : m->actions()) if (a->text() == "Pop Out") { a->trigger(); m->close(); wait(600); return; } } say("nothing to pop out"); };
 auto check = [&](bool on) { for (auto *b : w.findChildren<QCheckBox *>()) if (b->text().startsWith("Show Non-Video")) b->setChecked(on); wait(400); };
 call("1-nobody"); live(2, "a", true); wait(500); call("2-live-with-everyone"); check(false); call("3-live-only"); pop(); call("4-popped-out"); check(true); call("5-everyone-again"); check(false); call("6-live-only-again");
 for (QWidget *x : QApplication::topLevelWidgets()) if (x != &w && x->isVisible() && x->findChild<UI::VideoSurface *>()) x->close(); wait(600); call("7-window-closed"); pop(); live(2, "a", false); wait(500); call("8-stopped"); live(2, "a", true); wait(500); call("9-live-again");
 say("done"); return;
#endif
 const int copy = qEnvironmentVariableIntValue("COPY"); for (int i = 0; i < 100 * copy; i++) message(9000 * copy + i); wait(500); db("filled"); say(QString("tray '%1'").arg(w.findChild<QSystemTrayIcon *>() ? w.findChild<QSystemTrayIcon *>()->toolTip() : "none"));
 wait(20000); for (int i = 0; i < 10; i++) message(9000 * copy + 500 + i); wait(500); db("after 20 s"); say("done"); return;
 const QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODate), old = QDateTime::currentDateTimeUtc().addDays(-9).toString(Qt::ISODate);
 auto join = [&](int i, int uid, const char *n, QString at) { emit gw->gatewayMessageCreate(Discord::Message::fromJson({{"id",QString::number(7000000000000ll + i)},{"channel_id","111"},{"guild_id","100"},{"author",user(uid,n)},{"content",""},{"timestamp",at},{"edited_timestamp",QJsonValue::Null},{"type",7},{"flags",0},{"embeds",QJsonArray()},{"attachments",QJsonArray()},{"mentions",QJsonArray()},{"mention_roles",QJsonArray()},{"mention_everyone",false},{"pinned",false},{"tts",false}})); };
 join(1, 50, "OldJoiner", old); join(2, 51, "NewPerson", now); join(3, 52, "Another", now); join(4, 1000, "Me", now); wait(600);
 auto *view = w.findChild<UI::ChatView *>(); view->scrollToBottom(); wait(300);
 auto list = [&](const QString &n) { QString o; for (int r = 0; r < chat->rowCount(); r++) { auto x = chat->index(r, 0); if (x.data(UI::ChatModel::MessageTypeRole).toInt() == 7) o += QString("%1:%2 h=%3  ").arg(x.data(UI::ChatModel::UsernameRole).toString()).arg(x.data(UI::ChatModel::CanGreetRole).toBool()).arg(view->visualRect(x).height()); } say("[" + n + "] " + o); w.grab().save("shot_" + n + ".png"); };
 auto wave = [&](const QString &who) { for (int r = 0; r < chat->rowCount(); r++) { auto x = chat->index(r, 0); if (x.data(UI::ChatModel::UsernameRole).toString() != who) continue; auto rl = UI::ChatLayout::resolveLayout(view, x); QPointF p = QRectF(rl.layout.greetingRect).center(); for (auto t : { QEvent::MouseButtonPress, QEvent::MouseButtonRelease }) { QMouseEvent e(t, p, view->viewport()->mapToGlobal(p), Qt::LeftButton, t == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, Qt::NoModifier); QCoreApplication::sendEvent(view->viewport(), &e); } } };
 list("1-joins"); wave("NewPerson"); wait(100); list("2-waved"); wait(800);
 QTimer::singleShot(1500, [&] { if (auto *b = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) { say("message box: " + b->windowTitle() + " / " + b->text()); b->accept(); } else say("no message box"); });
 wave("Another"); wait(2500); list("3-failed");
 say("done"); return;
 std::function<QString(QMenu *)> dump = [&](QMenu *m) { QStringList o; for (QAction *a : m->actions()) { if (a->isSeparator()) { o << "--"; continue; } if (qobject_cast<QWidgetAction *>(a)) { o << "(widget)"; continue; } o << a->text() + (a->isCheckable() ? (a->isChecked() ? " [x]" : " [ ]") : "") + (a->isEnabled() ? "" : " (off)") + (a->menu() ? " {" + dump(a->menu()) + "}" : ""); } return o.join(" | "); };
 auto withMenu = [&](const QString &shot, const QString &pick, std::function<void()> open) { QTimer::singleShot(700, [&, shot, pick] { auto *m = qobject_cast<QMenu *>(QApplication::activePopupWidget()); if (!m) { say(shot + ": NO MENU"); return; } say("[" + shot + "] at " + QString("%1,%2 ").arg(m->x()).arg(m->y()) + dump(m)); QScreen *sc = w.screen(); sc->grabWindow(0).save("shot_" + shot + ".png"); QAction *hit = nullptr; for (QAction *a : m->actions()) { if (a->text() == pick) hit = a; if (a->menu()) for (QAction *b : a->menu()->actions()) if (b->text() == pick || b->text() == QString(pick).replace("&", "&&")) hit = b; } m->close(); if (hit) { say("  pick " + pick); hit->trigger(); } else if (!pick.isEmpty()) say("  NOT FOUND " + pick); }); open(); wait(500); };
 auto *header = w.findChild<UI::ServerHeader *>(); w.resize(1000, 640); w.move(40, 40); wait(300);
 say(QString("header '%1' menu=%2 at %3,%4").arg(header->text()).arg(header->isEnabled()).arg(header->mapToGlobal(QPoint()).x()).arg(header->mapToGlobal(QPoint()).y() + header->height()));
 w.grab().save("shot_a-window.png");
 withMenu("b-header", "", [&] { header->click(); });
 auto participant = [&](const QString &name) { return [&, name] { auto i = find(tree1->rootIndex(), name); QPoint p = tree1->visualRect(i).center(); QContextMenuEvent e(QContextMenuEvent::Mouse, p, tree1->viewport()->mapToGlobal(p)); QCoreApplication::sendEvent(tree1->viewport(), &e); }; };
 withMenu("c-mute", "Server Mute", participant("Ann"));
 emit gw->gatewayVoiceStateUpdate(Discord::VoiceState::fromJson({{"guild_id","100"},{"channel_id","112"},{"user_id","2"},{"session_id","a"},{"deaf",false},{"mute",true},{"self_deaf",false},{"self_mute",false},{"self_video",false},{"suppress",false}})); wait(200);
 withMenu("d-unmute", "Server Mute", participant("Ann"));
 withMenu("e-deafen", "Server Deafen", participant("Ann"));
 withMenu("f-move", "Meeting & more", participant("Ann"));
 withMenu("g-disconnect", "Disconnect", participant("Bob"));
 emit rail->guildClicked(1000, 200); wait(300); withMenu("h-other-server-header", "", [&] { header->click(); });
 emit gw->gatewayVoiceStateUpdate(Discord::VoiceState::fromJson({{"guild_id","200"},{"channel_id","211"},{"user_id","3"},{"session_id","z"},{"deaf",false},{"mute",false},{"self_deaf",false},{"self_mute",false},{"self_video",false},{"suppress",false}})); wait(300);
 withMenu("i-no-permission", "", participant("Bob"));
 emit rail->accountHomeClicked(1000); wait(300); say(QString("header '%1' menu=%2").arg(header->text()).arg(header->isEnabled())); w.grab().save("shot_j-dms.png");
 say("done"); }
