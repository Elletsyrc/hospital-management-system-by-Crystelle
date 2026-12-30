#include "lms.h"
#define SET(k) "(SELECT value FROM settings WHERE name='" k "')"
#define BOOKS "SELECT b.id ID,b.isbn ISBN,b.title Title,a.name Author,c.name Category,p.name Publisher,b.available Available,b.total Copies,b.cond Cond,IF(b.active,'Active','Archived') Status FROM books b LEFT JOIN authors a ON a.id=b.author_id LEFT JOIN categories c ON c.id=b.category_id LEFT JOIN publishers p ON p.id=b.publisher_id"
#define BF "ISBN|Title|Author ID|Category ID|Publisher ID|Copies|Condition"
#define LOANS "SELECT l.id ID,b.title Book,m.name Member,l.issued Issued,l.due Due,l.returned Returned,IF(l.returned IS NOT NULL,'Returned',IF(l.due<CURDATE(),'OVERDUE','Borrowed')) Status FROM loans l JOIN books b ON b.id=l.book_id JOIN members m ON m.id=l.member_id"
#define RES "SELECT r.id ID,b.title Book,m.name Member,r.created Requested,r.status Status,IF(r.status='APPROVED' AND b.available>0,'READY FOR PICKUP','') Notice FROM reservations r JOIN books b ON b.id=r.book_id JOIN members m ON m.id=r.member_id"
#define FINES "SELECT f.id ID,m.name Member,f.reason Reason,f.amount Amount,f.paid Paid,IF(f.waived,0,f.amount-f.paid) Balance,IF(f.waived,'Waived','') Note FROM fines f JOIN members m ON m.id=f.member_id"
#define OPEN " AND status IN('PENDING','APPROVED')"
#define NAMED(N,T) {N,3,4,"SELECT id ID,name Name FROM " T " ORDER BY id",{ \
 {"Add",3,4,"Name",0,"INSERT INTO " T "(name) VALUES({1})"}, \
 {"Edit",3,4,"Name","SELECT name FROM " T " WHERE id={i}","UPDATE " T " SET name={1} WHERE id={i}"}, \
 {"Remove",3,4,0,0,"DELETE FROM " T " WHERE id={i}"}}}
Mod mods[]={
 {"Catalog",1,4,BOOKS " WHERE b.active=1 OR {u} IN(SELECT id FROM users WHERE level>2)",{
  {"Add book",3,4,BF,0,"INSERT INTO books(isbn,title,author_id,category_id,publisher_id,total,available,cond) VALUES({1},{2},{3},{4},{5},{6},{6},{7})"},
  {"Edit",3,4,BF,"SELECT isbn,title,author_id,category_id,publisher_id,total,cond FROM books WHERE id={i}","UPDATE books SET isbn={1},title={2},author_id={3},category_id={4},publisher_id={5},available=available+{6}-total,total={6},cond={7} WHERE id={i} AND {6}>=total-available"},
  {"Archive",3,4,0,0,"UPDATE books SET active=0 WHERE id={i} AND available=total"},
  {"Restore",3,4,0,0,"UPDATE books SET active=1 WHERE id={i}"},
  {"Reserve",1,1,0,0,"INSERT INTO reservations(book_id,member_id,created) SELECT id,{m},NOW() FROM books WHERE id={i} AND active=1 AND {m}>0 AND NOT EXISTS(SELECT 1 FROM reservations WHERE book_id={i} AND member_id={m}" OPEN ")"}}},
 {"Members",2,4,"SELECT id ID,name Name,email Email,phone Phone,IF(active,'Active','Inactive') Status,IF(user_id IS NULL,'No','Yes') Login FROM members",{
  {"Register",2,4,"Name|Email|Phone",0,"INSERT INTO members(name,email,phone) VALUES({1},{2},{3})"},
  {"Edit",3,4,"Name|Email|Phone","SELECT name,email,phone FROM members WHERE id={i}","UPDATE members SET name={1},email={2},phone={3} WHERE id={i}"},
  {"Deactivate",3,4,0,0,"UPDATE members SET active=0 WHERE id={i}"},
  {"Activate",3,4,0,0,"UPDATE members SET active=1 WHERE id={i}"},
  {"Create login",3,4,"Username|Password",0,"INSERT INTO users(username,salt,pass,name,level) SELECT {1},UUID(),{2},name,1 FROM members WHERE id={i} AND user_id IS NULL;UPDATE users SET pass=SHA2(CONCAT(salt,pass),256) WHERE id=LAST_INSERT_ID();UPDATE members SET user_id=LAST_INSERT_ID() WHERE id={i}"}}},
 {"Borrowing",2,4,LOANS " ORDER BY l.id DESC",{
  {"Issue",2,4,"Book ID|Member ID",0,"UPDATE books b,members m SET b.available=b.available-1 WHERE b.id={1} AND m.id={2} AND b.active=1 AND m.active=1 AND b.available>(SELECT COUNT(*) FROM reservations WHERE book_id={1} AND member_id<>{2} AND status='APPROVED') AND (SELECT COUNT(*) FROM loans WHERE member_id={2} AND returned IS NULL)<" SET("max_loans") ";INSERT INTO loans(book_id,member_id,issued,due) VALUES({1},{2},CURDATE(),CURDATE()+INTERVAL " SET("loan_days") " DAY);UPDATE reservations SET status='FULFILLED' WHERE book_id={1} AND member_id={2}" OPEN},
  {"Return",2,4,0,0,"UPDATE loans SET returned=CURDATE() WHERE id={i} AND returned IS NULL;UPDATE books SET available=available+1 WHERE id=(SELECT book_id FROM loans WHERE id={i});INSERT INTO fines(loan_id,member_id,reason,amount) SELECT id,member_id,'Overdue',DATEDIFF(returned,due)*" SET("fine_per_day") " FROM loans WHERE id={i} AND returned>due"},
  {"Renew",2,4,0,0,"UPDATE loans SET due=due+INTERVAL " SET("loan_days") " DAY WHERE id={i} AND returned IS NULL AND due>=CURDATE()"}}},
 {"Reservations",2,4,RES " ORDER BY r.status,r.created",{
  {"Record",2,4,"Book ID|Member ID",0,"INSERT INTO reservations(book_id,member_id,created) SELECT b.id,m.id,NOW() FROM books b,members m WHERE b.id={1} AND m.id={2} AND b.active=1 AND m.active=1 AND NOT EXISTS(SELECT 1 FROM reservations WHERE book_id={1} AND member_id={2}" OPEN ")"},
  {"Approve",3,4,0,0,"UPDATE reservations SET status='APPROVED' WHERE id={i} AND status='PENDING'"},
  {"Reject",3,4,0,0,"UPDATE reservations SET status='REJECTED' WHERE id={i} AND status='PENDING'"},
  {"Cancel",2,4,0,0,"UPDATE reservations SET status='CANCELLED' WHERE id={i}" OPEN}}},
 {"Fines",2,4,FINES,{
  {"Create fine",3,4,"Member ID|Reason|Amount",0,"INSERT INTO fines(member_id,reason,amount) SELECT id,{2},{3} FROM members WHERE id={1} AND {3}>0"},
  {"Pay",2,4,"Amount",0,"UPDATE fines SET paid=paid+{1} WHERE id={i} AND waived=0 AND {1}>0 AND {1}<=amount-paid;INSERT INTO payments(fine_id,amount,paid_at,user_id) VALUES({i},{1},NOW(),{u})"},
  {"Adjust",3,4,"New amount","SELECT amount FROM fines WHERE id={i}","UPDATE fines SET amount={1} WHERE id={i} AND {1}>=paid"},
  {"Waive",3,4,0,0,"UPDATE fines SET waived=1 WHERE id={i}"}}},
 NAMED("Categories","categories"), NAMED("Authors","authors"), NAMED("Publishers","publishers"),
 {"Users",4,4,"SELECT id ID,username Username,name Name,level Level,CASE active WHEN 1 THEN 'Active' WHEN 2 THEN 'PENDING' ELSE 'Inactive' END Status FROM users ORDER BY active=2 DESC,id",{
  {"Approve",4,4,0,0,"UPDATE users SET active=1 WHERE id={i} AND active=2;INSERT INTO members(user_id,name,email,phone) SELECT id,name,email,'-' FROM users WHERE id={i} AND level=1 AND NOT EXISTS(SELECT 1 FROM members WHERE user_id={i})"},
  {"Reject",4,4,0,0,"DELETE FROM users WHERE id={i} AND active=2"},
  {"Add user",4,4,"Username|Password|Name|Role",0,"INSERT INTO users(username,salt,pass,name,level) VALUES({1},UUID(),{2},{3},{4});UPDATE users SET pass=SHA2(CONCAT(salt,pass),256) WHERE id=LAST_INSERT_ID()"},
  {"Edit",4,4,"Name|Role","SELECT name,level FROM users WHERE id={i}","UPDATE users SET name={1},level={2} WHERE id={i} AND id<>{u}"},
  {"Reset password",4,4,"Password",0,"UPDATE users SET pass=SHA2(CONCAT(salt,{1}),256) WHERE id={i}"},
  {"Deactivate",4,4,0,0,"UPDATE users SET active=0 WHERE id={i} AND id<>{u} AND active=1"},
  {"Activate",4,4,0,0,"UPDATE users SET active=1 WHERE id={i} AND active=0"}}},
 {"Settings",4,4,"SELECT id ID,name Setting,value Value FROM settings",{
  {"Edit",4,4,"Value","SELECT value FROM settings WHERE id={i}","UPDATE settings SET value={1} WHERE id={i} AND {1}>0"},
  {"Backup",4,4,0,0,"BACKUP"}}},
 {"Audit Log",4,4,"SELECT a.id ID,u.username User,a.action Action,a.at Time FROM audit a JOIN users u ON u.id=a.user_id ORDER BY a.id DESC LIMIT 1000"},
 {"My Loans",1,1,LOANS " WHERE l.member_id={m}"},
 {"My Requests",1,1,RES " WHERE r.member_id={m}",{{"Cancel",1,1,0,0,"UPDATE reservations SET status='CANCELLED' WHERE id={i} AND member_id={m}" OPEN}}},
 {"My Fines",1,1,FINES " WHERE f.member_id={m}"},
 {"My Profile",1,1,"SELECT id ID,name Name,email Email,phone Phone FROM members WHERE id={m}",{
  {"Update contact",1,1,"Email|Phone","SELECT email,phone FROM members WHERE id={m}","UPDATE members SET email={1},phone={2} WHERE id={m}"},
  {"Password",1,1,"Password",0,"UPDATE users SET pass=SHA2(CONCAT(salt,{1}),256) WHERE id={u}"}}},
 {0}
};
