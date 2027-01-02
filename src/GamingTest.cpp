#include <QPushButton>
#include <QLabel>
#include <QMouseEvent>
#include <QDialogButtonBox>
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
#include "UI/MemberList/MemberListModel.hpp"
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
static QByteArray restMessages() { QJsonArray a; const bool second = !qEnvironmentVariableIsEmpty("COPY"); for (int i = 30; i > 0; i--) if (!second || (i != 25 && i != 28 && i != 30)) a.append(QJsonObject{{"id",QString::number(6000000000000ll + i)},{"channel_id","111"},{"author",QJsonObject{{"id","2"},{"username","Ann"},{"global_name","Ann"},{"avatar",QJsonValue::Null}}},{"content",QString("From the server %1").arg(i)},{"timestamp","2026-12-28T01:00:00Z"},{"edited_timestamp",QJsonValue::Null},{"type",0},{"flags",0},{"embeds",QJsonArray()},{"attachments",QJsonArray()},{"mentions",QJsonArray()},{"mention_roles",QJsonArray()},{"mention_everyone",false},{"pinned",false},{"tts",false}}); return QJsonDocument(a).toJson(QJsonDocument::Compact); }
static QString lastNonce;
static void serve() { auto *srv = new QTcpServer(qApp); srv->listen(QHostAddress::LocalHost, 18080); QObject::connect(srv, &QTcpServer::newConnection, [srv] { while (auto *c = srv->nextPendingConnection()) QObject::connect(c, &QTcpSocket::readyRead, c, [c] { QByteArray q = c->readAll(); QByteArray first = q.left(q.indexOf('\r')); if (q.contains("\"nonce\"")) { auto k = q.indexOf("\"nonce\":\"") + 9; lastNonce = q.mid(k, q.indexOf('"', k) - k); } if (!first.startsWith("GET")) say("   http " + first.left(90) + "  " + q.mid(q.indexOf("\r\n\r\n") + 4)); const bool dm = first.startsWith("GET") && first.contains("/channels/900/messages"); bool m = dm || first.contains("/channels/111/messages"); static int greets = 0; const bool greet = first.contains("/greet"); if (greet) greets++; const bool ok = (first.startsWith("PUT") && first.contains("/relationships/61") && !q.contains("confirm_stranger")) ? false : first.contains("/interactions") || first.contains("/threads/search") || (first.contains("/scheduled-messages") && !q.contains("toomany")) || ((first.contains("/channels") || first.contains("/relationships")) && !first.startsWith("GET") && !q.contains("fail")) || m || (greet && greets == 1); const bool search = first.contains("/threads/search"); const bool sched = first.startsWith("GET /users/@me/scheduled-messages"); QByteArray body = dm ? restMessages().replace("\"111\"", "\"900\"") : m ? restMessages() : sched ? QByteArray(R"([{"scheduled_message_id":"9002","send_at_timestamp":"2027-01-05T14:00:00.000000+00:00","state":0,"attachment_uploads":[{}],"create_args":{"channel_id":"900","content":"hi Ann","flags":4096}},{"scheduled_message_id":"9001","send_at_timestamp":"2027-01-04T14:00:00.000000+00:00","state":0,"attachment_uploads":[],"create_args":{"channel_id":"111","content":"good morning","flags":0}},{"scheduled_message_id":"9003","send_at_timestamp":"2027-01-06T14:00:00.000000+00:00","state":4,"attachment_uploads":[],"create_args":{"channel_id":"4040","content":"gone","flags":0}}])") : (first.contains("/relationships/61") && !q.contains("confirm_stranger")) ? QByteArray(R"({"message":"You must confirm the friend request to add this user.","code":80013})") : q.contains("toomany") ? QByteArray(R"({"message":"Too many","code":640003})") : search ? QByteArray(R"({"has_more":false,"threads":[{"id":"7000","type":11,"guild_id":"100","parent_id":"150","owner_id":"2","name":"Bug post","applied_tags":["1"],"message_count":3,"last_message_id":"7001","thread_metadata":{"archived":false,"locked":false,"auto_archive_duration":1440,"archive_timestamp":"2026-12-29T01:00:00Z"}},{"id":"7100","type":11,"guild_id":"100","parent_id":"150","owner_id":"1000","name":"Old post","applied_tags":[],"message_count":1,"last_message_id":"7101","thread_metadata":{"archived":true,"locked":false,"auto_archive_duration":1440,"archive_timestamp":"2026-12-01T01:00:00Z"}}],"first_messages":[]})") : QByteArray("{}"); c->write("HTTP/1.1 " + QByteArray(ok ? "200 OK" : "404 Not Found") + "\r\nContent-Type: application/json\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body); c->disconnectFromHost(); }); }); }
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

 Q_UNUSED(rel); Q_UNUSED(types); Q_UNUSED(name); Q_UNUSED(onTree); Q_UNUSED(press); Q_UNUSED(pick);
 auto *view = w.findChild<UI::ChatView *>(); auto *msgs = inst->messages(); auto *input = w.findChild<UI::MessageInput *>();
 emit rail->guildClicked(1000, 100); wait(300); tree1->setCurrentIndex(find(tree1->rootIndex(), "general")); wait(1500);
 auto pollJson = [&](const QString &q, QJsonArray texts, bool multi, int hours, const QJsonValue &results) { QJsonArray a; int n = 1; for (auto t : texts) { QJsonObject m{{"text",t}}; if (n == 1) m["emoji"] = QJsonObject{{"id",QJsonValue::Null},{"name",QString::fromUtf8("\xF0\x9F\x8D\x95")}}; a.append(QJsonObject{{"answer_id",n++},{"poll_media",m}}); } QJsonObject p{{"question",QJsonObject{{"text",q}}},{"answers",a},{"expiry",QDateTime::currentDateTimeUtc().addSecs(hours * 3600 - 30).toString(Qt::ISODateWithMs)},{"allow_multiselect",multi},{"layout_type",1}}; if (results.isObject()) p["results"] = results; return p; };
 auto post = [&](const char *id, int author, QJsonObject poll, int type, QJsonArray embeds) { QJsonObject o{{"id",id},{"channel_id","111"},{"guild_id","100"},{"author",user(author, author == 1000 ? "Me" : "Ann")},{"content",""},{"timestamp","2026-12-31T13:32:00Z"},{"edited_timestamp",QJsonValue::Null},{"type",type},{"flags",0},{"embeds",embeds},{"attachments",QJsonArray()},{"mentions",QJsonArray()}}; if (!poll.isEmpty()) o["poll"] = poll; emit gw->gatewayMessageCreate(Discord::Message::fromJson(o)); wait(300); };
 auto cnt = [](int id, int n, bool me) { return QJsonObject{{"id",id},{"count",n},{"me_voted",me}}; };
 auto idx = [&](const char *id) { return chat->index(chat->rowForMessage(Snowflake(QString(id).toULongLong())), 0); };
 auto show = [&](const QString &n, const char *id) { auto d = idx(id).data(UI::ChatModel::PollRole).value<PollData>(); QStringList t; for (auto &a : d.poll.answers) t << QString("%1=%2%3").arg(a.text).arg(a.votes).arg(a.mine ? "*" : ""); say(QString("[%1] usable=%2 results=%3 final=%4 | %5").arg(n).arg(d.usable).arg(d.showsResults).arg(d.poll.isFinal).arg(t.join(", "))); };
 auto clickAt = [&](const QPoint &p) { for (auto t : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease}) { QMouseEvent e(t, p, view->viewport()->mapToGlobal(p), Qt::LeftButton, t == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, Qt::NoModifier); QApplication::sendEvent(view->viewport(), &e); } wait(500); };
 auto answer = [&](const char *id, int i) { view->scrollTo(idx(id)); auto r = UI::ChatLayout::resolveLayout(view, idx(id)); clickAt(r.layout.pollLayout.answerRects[i].center()); };
 auto action = [&](const char *id) { view->scrollTo(idx(id)); auto r = UI::ChatLayout::resolveLayout(view, idx(id)); say("   action '" + UI::ChatLayout::pollActionText(r.ctx.poll) + "'"); clickAt(r.layout.pollLayout.actionRect.center()); };
 auto vote = [&](const char *id, const char *who, int a, bool add) { auto v = Discord::MessagePollVote::fromJson({{"user_id",who},{"channel_id","111"},{"message_id",id},{"answer_id",a}}); v.added = add; emit gw->gatewayMessagePollVote(v); wait(200); };
 const char *one = "7000000000001", *many = "7000000000002", *over = "7000000000003";
 post(one, 2, pollJson("What should we eat after the match on Saturday evening when everyone is back?", {"Pizza","Tacos","Burgers & fries"}, false, 23, QJsonObject{{"is_finalized",false},{"answer_counts",QJsonArray{cnt(1,3,false),cnt(2,1,false)}}}), 0, {});
 post(many, 1000, pollJson("Which maps?", {"Mirage","Inferno","Nuke"}, true, 72, QJsonValue()), 0, {});
 show("start", one); shoot("before"); action(one); show("shown", one); action(one); show("hidden", one);
 answer(one, 1); show("voted tacos", one); vote(one, "1000", 2, true); show("own echo", one); vote(one, "3", 1, true); show("Bob votes pizza", one);
 answer(one, 0); show("changed to pizza", one); vote(one, "1000", 2, false); vote(one, "1000", 1, true); show("echoes", one);
 answer(many, 0); answer(many, 2); show("two answers", many); answer(many, 0); show("one taken back", many); shoot("voted");
 msgs->keepFewInMemory(true); vote(one, "2", 3, true); show("Ann votes, not in memory maybe", one); msgs->keepFewInMemory(false);
 action(one); show("removed", one);
 answer(one, 1);
 { auto p = pollJson("What should we eat after the match on Saturday evening when everyone is back?", {"Pizza","Tacos","Burgers & fries"}, false, 0, QJsonObject{{"is_finalized",true},{"answer_counts",QJsonArray{cnt(1,4,false),cnt(2,2,false),cnt(3,1,false)}}}); emit gw->gatewayMessageUpdate(Discord::Message::fromJson({{"id",one},{"channel_id","111"},{"poll",p}})); wait(300); show("ended", one); }
 answer(one, 0); show("click after end", one);
 auto f = [](const char *n, const char *v) { return QJsonObject{{"name",n},{"value",v},{"inline",false}}; };
 post(over, 2, {}, 46, {QJsonObject{{"type","poll_result"},{"fields",QJsonArray{f("poll_question_text","What should we eat?"),f("victor_answer_votes","4"),f("total_votes","7"),f("victor_answer_id","1"),f("victor_answer_text","Pizza"),f("victor_answer_emoji_name","\xF0\x9F\x8D\x95")}}}});
 say("result text: " + idx(over).data(UI::ChatModel::ContentRole).toString() + " / " + idx(over).data(UI::ChatModel::HtmlRole).toString()); shoot("ended");
 for (const char *id : {one, many}) { QTimer::singleShot(300, &w, [&] { if (auto *m = qobject_cast<QMenu *>(QApplication::activePopupWidget())) { QStringList t; for (auto *a : m->actions()) t << a->text(); say("   menu: " + t.join(",")); QAction *e = nullptr; for (auto *a : m->actions()) if (a->text() == "End Poll Now") e = a; m->close(); if (e) e->trigger(); } }); view->scrollTo(idx(id)); const QPoint p = view->visualRect(idx(id)).center(); QContextMenuEvent c(QContextMenuEvent::Mouse, p, view->viewport()->mapToGlobal(p)); QApplication::sendEvent(view->viewport(), &c); wait(600); }
 { QToolButton *b = nullptr; for (auto *t : input->findChildren<QToolButton *>()) { if (t->isVisible()) say("   button " + t->toolTip()); if (t->toolTip() == "Create a poll") b = t; } if (b) b->click(); wait(300);
   if (auto *d = QApplication::activeModalWidget()) { auto post = [&] { for (auto *x : d->findChildren<QPushButton *>()) if (x->text() == "Post") return x; return (QPushButton *)nullptr; }(); auto e = d->findChildren<QLineEdit *>(); say(QString("post enabled %1, %2 fields").arg(post->isEnabled()).arg(e.size())); e[0]->setText("Scrim tonight?"); e[1]->setText("Yes"); e[2]->setText(" "); for (auto *x : d->findChildren<QPushButton *>()) if (x->text() == "Add Another Answer") { x->click(); } wait(100); d->findChildren<QLineEdit *>().last()->setText("Maybe later"); say(QString("post enabled %1").arg(post->isEnabled())); d->grab().save("shot_create.png"); post->click(); } else say("no popup"); wait(800); }
 tree1->setCurrentIndex(find(tree1->rootIndex(), "notes")); wait(500); tree1->setCurrentIndex(find(tree1->rootIndex(), "general")); wait(1000); if (chat->rowForMessage(Snowflake(7000000000002ull)) >= 0) show("reopened", many);
 say("done"); return;
 }
 say("done"); }
