'use strict';

const fs = require('node:fs');
const path = require('node:path');
const { DatabaseSync } = require('node:sqlite');

/** @param {string} reports */
function openBoard(reports) {
  const dir = path.join(reports, '.board');
  fs.mkdirSync(dir, { recursive: true, mode: 0o700 });
  const db = new DatabaseSync(path.join(dir, 'board.sqlite'));
  db.exec(`
    PRAGMA busy_timeout = 3000;
    PRAGMA foreign_keys = ON;
    PRAGMA journal_mode = WAL;
    CREATE TABLE IF NOT EXISTS users (
      id INTEGER PRIMARY KEY, name TEXT NOT NULL, canonical TEXT UNIQUE NOT NULL,
      salt BLOB, hash BLOB
    ) STRICT;
    INSERT OR IGNORE INTO users(name,canonical) VALUES ('admin','admin');
    CREATE TABLE IF NOT EXISTS sessions (
      digest TEXT PRIMARY KEY, uid INTEGER NOT NULL REFERENCES users, expires INTEGER NOT NULL
    ) STRICT;
    CREATE INDEX IF NOT EXISTS expiry ON sessions(expires);
    CREATE TABLE IF NOT EXISTS posts (
      id INTEGER PRIMARY KEY, uid INTEGER NOT NULL REFERENCES users, created TEXT NOT NULL,
      title TEXT NOT NULL, body TEXT NOT NULL, type TEXT NOT NULL,
      bugVersion TEXT NOT NULL, steps TEXT NOT NULL, expected TEXT NOT NULL, actual TEXT NOT NULL,
      status TEXT NOT NULL DEFAULT 'new', pinned INTEGER NOT NULL DEFAULT 0, version TEXT NOT NULL DEFAULT ''
    ) STRICT;
    CREATE TABLE IF NOT EXISTS images (
      post INTEGER PRIMARY KEY REFERENCES posts, mime TEXT NOT NULL, data BLOB NOT NULL
    ) STRICT;
    CREATE TABLE IF NOT EXISTS votes (
      post INTEGER NOT NULL REFERENCES posts, uid INTEGER NOT NULL REFERENCES users,
      PRIMARY KEY(post,uid)
    ) STRICT;
    CREATE TABLE IF NOT EXISTS comments (
      id INTEGER PRIMARY KEY, post INTEGER NOT NULL REFERENCES posts, uid INTEGER NOT NULL REFERENCES users,
      dev INTEGER NOT NULL, body TEXT NOT NULL, created TEXT NOT NULL
    ) STRICT;
    CREATE TABLE IF NOT EXISTS history (
      id INTEGER PRIMARY KEY, post INTEGER NOT NULL REFERENCES posts, uid INTEGER NOT NULL REFERENCES users,
      status TEXT NOT NULL, reply TEXT NOT NULL, version TEXT NOT NULL, created TEXT NOT NULL
    ) STRICT;
  `);

  const queries = new Map();
  function sql(source) {
    if (!queries.has(source)) queries.set(source, db.prepare(source));
    return queries.get(source);
  }

  function transaction(fn, write = true) {
    db.exec(write ? 'BEGIN IMMEDIATE' : 'BEGIN');
    try {
      const result = fn();
      db.exec('COMMIT');
      return result;
    } catch (err) {
      db.exec('ROLLBACK');
      throw err;
    }
  }

  function snapshot(user) {
    return transaction(() => {
      const posts = sql(`
        SELECT p.id,title,body,type,status,name AS author,created,pinned,version,
               bugVersion,steps,expected,actual,
               EXISTS(SELECT 1 FROM images WHERE post=p.id) AS image,
               (SELECT count(*) FROM votes WHERE post=p.id) AS votes,
               EXISTS(SELECT 1 FROM votes WHERE post=p.id AND uid=?) AS voted
        FROM posts p JOIN users u ON p.uid=u.id ORDER BY pinned DESC,p.id DESC
      `).all(user?.id ?? null);
      const index = new Map();
      for (const p of posts) {
        p.pinned = !!p.pinned;
        p.image = !!p.image;
        p.voted = !!p.voted;
        p.comments = [];
        p.history = [];
        index.set(p.id, p);
      }
      for (const { post, dev, ...comment } of sql(`
        SELECT post,name AS author,dev,body,created FROM comments c
        JOIN users u ON c.uid=u.id ORDER BY c.id
      `).iterate()) index.get(post).comments.push({ ...comment, dev: !!dev });
      for (const { post, ...event } of sql(`
        SELECT post,status,name AS author,created,reply,version FROM history h
        JOIN users u ON h.uid=u.id ORDER BY h.id
      `).iterate()) index.get(post).history.push(event);
      return { user: user ? { name: user.name, dev: user.dev } : null, posts };
    }, false);
  }

  function saveImage(id, image) {
    if (image === undefined) return;
    if (!image) sql('DELETE FROM images WHERE post=?').run(id);
    else sql('INSERT OR REPLACE INTO images VALUES (?,?,?)').run(id, image.mime, image.data);
  }

  function record(id, uid, status, reply, version, created) {
    sql('INSERT INTO history(post,uid,status,reply,version,created) VALUES (?,?,?,?,?,?)')
      .run(id, uid, status, reply, version, created);
  }

  return {
    snapshot,
    account: key => sql('SELECT * FROM users WHERE canonical=?').get(key),
    image: id => sql('SELECT mime,data FROM images WHERE post=?').get(id),
    owner: id => sql('SELECT uid FROM posts WHERE id=?').get(id)?.uid,
    session: digest => sql(`
      SELECT id,name,canonical FROM sessions JOIN users ON uid=id WHERE digest=? AND expires>?
    `).get(digest, Date.now()),
    logout: digest => sql('DELETE FROM sessions WHERE digest=?').run(digest),
    signIn(account, old, digest, expires) {
      return transaction(() => {
        let { id, name, canonical, salt, hash } = account;
        if (!id) {
          const result = sql('INSERT INTO users(name,canonical,salt,hash) VALUES (?,?,?,?) ON CONFLICT(canonical) DO NOTHING')
            .run(name, canonical, salt, hash);
          if (!result.changes) return null;
          id = result.lastInsertRowid;
        }
        sql('DELETE FROM sessions WHERE expires<=?').run(Date.now());
        sql('DELETE FROM sessions WHERE digest=?').run(old);
        sql('INSERT INTO sessions VALUES (?,?,?)').run(digest, id, expires);
        return { id, name, canonical };
      });
    },
    save(uid, id, fields, image) {
      transaction(() => {
        if (id) {
          const result = sql(`UPDATE posts SET title=?,body=?,type=?,bugVersion=?,steps=?,expected=?,actual=?
                              WHERE id=? AND uid=?`).run(...fields, id, uid);
          if (result.changes !== 1) throw new Error('Post ownership changed');
        } else {
          const now = new Date().toISOString();
          id = sql(`INSERT INTO posts(uid,created,title,body,type,bugVersion,steps,expected,actual)
                    VALUES (?,?,?,?,?,?,?,?,?)`).run(uid, now, ...fields).lastInsertRowid;
          record(id, uid, 'new', '', '', now);
        }
        saveImage(id, image);
      });
    },
    vote(uid, id) {
      transaction(() => {
        if (!sql('DELETE FROM votes WHERE post=? AND uid=?').run(id, uid).changes)
          sql('INSERT INTO votes VALUES (?,?)').run(id, uid);
      });
    },
    comment(user, id, body) {
      sql('INSERT INTO comments(post,uid,dev,body,created) VALUES (?,?,?,?,?)')
        .run(id, user.id, Number(user.dev), body, new Date().toISOString());
    },
    moderate(uid, id, status, reply, pinned, version) {
      transaction(() => {
        sql('UPDATE posts SET status=?,pinned=?,version=? WHERE id=?').run(status, Number(pinned), version, id);
        record(id, uid, status, reply, version, new Date().toISOString());
      });
    }
  };
}

module.exports = { openBoard };
