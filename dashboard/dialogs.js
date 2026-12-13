(() => {
  'use strict';

  const types = { idea: 'Идея', bug: 'Ошибка', improvement: 'Улучшение' };
  const statuses = {
    new: 'Предложения', accepted: 'Взяли на реализацию',
    doing: 'В разработке', done: 'Готово', declined: 'Отклонено'
  };
  const dates = new Intl.DateTimeFormat('ru-RU', { dateStyle: 'medium', timeStyle: 'short' });
  const meta = item => {
    const date = new Date(item.created);
    return el('small', [item.author, isNaN(date) ? '' : dates.format(date)].filter(Boolean).join(' · '));
  };

  function el(tag, text, className) {
    const node = document.createElement(tag);
    if (text != null) node.textContent = text;
    if (className) node.className = className;
    return node;
  }

  function button(text, click, className) {
    const node = el('button', text, className);
    node.type = click ? 'button' : 'submit';
    if (click) node.addEventListener('click', click);
    return node;
  }

  function field(parent, label, name, value, max, min = 0, kind = 'text') {
    const wrap = el('label', label);
    const input = el(kind === 'textarea' ? 'textarea' : 'input');
    if (kind !== 'textarea') input.type = kind;
    Object.assign(input, { name, value: value ?? '', maxLength: max, minLength: min, required: min > 0 });
    input.addEventListener('input', () => input.setCustomValidity(''));
    wrap.append(input);
    parent.append(wrap);
    return input;
  }

  function select(parent, label, name, options, value) {
    const wrap = el('label', label);
    const input = el('select');
    input.name = name;
    for (const [key, text] of Object.entries(options)) input.add(new Option(text, key));
    input.value = value;
    wrap.append(input);
    parent.append(wrap);
    return input;
  }

  function check(parent, label, name, checked = false) {
    const wrap = el('label', null, 'bd-check');
    const input = el('input');
    Object.assign(input, { type: 'checkbox', name, checked });
    wrap.append(input, label);
    parent.append(wrap);
    return input;
  }

  function validate(form) {
    for (const input of form.querySelectorAll('input[minlength],textarea')) {
      if (input.matches(':disabled')) continue;
      const value = input.type === 'password' ? input.value : input.value.trim();
      const min = input.required ? Math.max(1, input.minLength) : 0;
      input.setCustomValidity(value.length < min ? `Введите не менее ${min} симв.` : '');
    }
    return form.reportValidity();
  }

  function bind(form, caption, submit) {
    const error = el('div', null, 'bd-error');
    error.setAttribute('role', 'alert');
    form.append(error, button(caption, null, 'bd-main'));
    form.addEventListener('submit', async event => {
      event.preventDefault();
      const dialog = form.closest('dialog');
      if (dialog.inert || !validate(form)) return;
      error.textContent = '';
      const data = {};
      for (const [key, val] of new FormData(form)) {
        if (typeof val === 'string') data[key] = key === 'password' ? val : val.trim();
      }
      dialog.inert = true;
      try {
        await submit(data);
      } catch (err) {
        error.textContent = err.message || 'Не удалось сохранить изменения.';
        error.scrollIntoView({ block: 'nearest' });
      } finally {
        dialog.inert = false;
      }
    });
  }

  function auth(dialog, main, after) {
    const tabs = el('div', null, 'bd-row');
    const login = button('Вход', () => switchMode(false));
    const register = button('Регистрация', () => switchMode(true));
    tabs.append(login, register);
    const form = el('form');
    main.append(tabs, form);
    const name = field(form, 'Имя пользователя · 3–24 символа', 'name', '', 24, 3);
    name.autocomplete = 'username';
    name.autofocus = true;
    const password = field(form, 'Пароль · 10–128 символов', 'password', '', 128, 10, 'password');
    let creating;
    function switchMode(next) {
      creating = next;
      login.setAttribute('aria-pressed', !next);
      register.setAttribute('aria-pressed', next);
      password.autocomplete = next ? 'new-password' : 'current-password';
      form.querySelector('button').textContent = next ? 'Зарегистрироваться' : 'Войти';
      form.querySelector('.bd-error').textContent = '';
    }
    bind(form, 'Войти', async data => {
      const state = await window.boardUI.send(creating ? 'register' : 'login', data);
      dialog.close();
      after?.(state);
    });
    switchMode(false);
  }

  function suggestions(box, title, id) {
    box.replaceChildren();
    const words = text => new Set(text.toLowerCase().replaceAll('ё', 'е').match(/[а-яa-z0-9]{3,}/g));
    const query = words(title);
    if (!query.size) return;
    const matches = window.boardUI.state().posts
      .filter(p => !p.demo && p.id !== id)
      .map(p => {
        const tokens = words(p.title);
        const hits = [...tokens].filter(word => query.has(word)).length;
        return { p, score: 2 * hits / (query.size + tokens.size) };
      })
      .filter(item => item.score >= 0.32)
      .sort((a, b) => b.score - a.score).slice(0, 3);
    if (matches.length) box.append(el('small', 'Похожие карточки'));
    for (const { p } of matches) {
      box.append(button(`#${p.id} · ${p.title}`, () => open('view', p), 'bd-link'));
    }
  }

  function readImage(file) {
    if (!['image/png', 'image/jpeg', 'image/webp'].includes(file.type) ||
        !file.size || file.size > 1024 * 1024) {
      throw new Error('Выберите PNG, JPEG или WebP размером до 1 МБ.');
    }
    return new Promise((resolve, reject) => {
      const reader = new FileReader();
      reader.onload = () => resolve(reader.result);
      reader.onerror = () => reject(new Error('Не удалось прочитать файл.'));
      reader.readAsDataURL(file);
    });
  }

  function screenshot(post) {
    const image = el('img');
    image.alt = 'Скриншот к публикации';
    image.src = '/stats/api/image/' + encodeURIComponent(post.id);
    return image;
  }

  function editor(dialog, main, post, after) {
    const form = el('form');
    main.append(form);
    const type = select(form, 'Тип публикации', 'type', types, post?.type || 'idea');
    const title = field(form, 'Название · 5–110 символов', 'title', post?.title, 110, 5);
    title.autofocus = true;
    const similar = el('div', null, 'bd-similar');
    similar.setAttribute('aria-live', 'polite');
    form.append(similar);
    title.oninput = () => suggestions(similar, title.value, post?.id);
    field(form, 'Описание · 10–4000 символов', 'body', post?.body, 4000, 10, 'textarea').rows = 5;
    const bug = el('fieldset');
    form.append(bug);
    field(bug, 'Версия скрипта', 'bugVersion', post?.bugVersion, 30, 1);
    field(bug, 'Шаги для воспроизведения', 'steps', post?.steps, 1500, 1, 'textarea');
    field(bug, 'Ожидаемое поведение', 'expected', post?.expected, 1500, 1, 'textarea');
    field(bug, 'Фактическое поведение', 'actual', post?.actual, 1500, 1, 'textarea');
    type.onchange = () => { bug.disabled = bug.hidden = type.value !== 'bug'; };
    type.onchange();

    const upload = el('label', 'Скриншот · PNG, JPEG или WebP до 1 МБ (необязательно)');
    const file = el('input');
    file.type = 'file';
    file.accept = 'image/png,image/jpeg,image/webp';
    upload.append(file);
    let remove;
    if (post?.image) {
      form.append(screenshot(post));
      remove = check(form, 'Удалить скриншот', 'remove');
      remove.onchange = () => { if (remove.checked) file.value = ''; };
      file.onchange = () => { if (file.files.length) remove.checked = false; };
    }
    form.append(upload);
    bind(form, post ? 'Сохранить изменения' : 'Опубликовать', async data => {
      delete data.remove;
      const payload = { bugVersion: '', steps: '', expected: '', actual: '', ...data };
      if (post) payload.id = post.id;
      if (file.files.length) payload.image = await readImage(file.files[0]);
      else if (remove?.checked) payload.image = '';
      const state = await window.boardUI.send(post ? 'edit' : 'post', payload);
      dialog.close();
      after?.(state);
    });
  }

  function moderation(main, post, send) {
    const panel = el('details');
    const form = el('form');
    panel.append(el('summary', 'Управление публикацией'), form);
    main.append(panel);
    const status = select(form, 'Статус', 'status', statuses, post.status);
    const reply = field(form, 'Ответ разработчика', 'reply', '', 1500, 0, 'textarea');
    const hint = el('small');
    form.append(hint);
    status.onchange = () => {
      reply.required = status.value === 'declined';
      reply.setCustomValidity('');
      hint.textContent = reply.required ? 'Укажите причину отклонения.' : 'Ответ появится в истории статусов.';
    };
    status.onchange();
    field(form, 'Версия обновления (необязательно)', 'version', post.version, 30);
    const pinned = check(form, 'Закрепить публикацию', 'pinned', post.pinned);
    bind(form, 'Применить', data => send('moderate', { ...data, pinned: pinned.checked }));
  }

  function historyPanel(main, history) {
    const panel = el('details');
    panel.append(el('summary', 'История статусов · ' + history.length));
    for (const event of history) {
      const entry = el('article');
      entry.append(el('strong', statuses[event.status]), meta(event));
      if (event.version) entry.append(el('small', 'Версия ' + event.version));
      if (event.reply) entry.append(el('p', event.reply));
      panel.append(entry);
    }
    main.append(panel);
  }

  function view(dialog, main, post) {
    const { user } = window.boardUI.state();
    const { comments = [], history = [], demo, id } = post;
    const latest = [...history].sort((a, b) => Date.parse(b.created) - Date.parse(a.created));
    const reply = latest.find(item => item.reply);
    function refresh(state, scrollToComments = false) {
      if (!dialog.open) return;
      const updated = state.posts.find(p => !p.demo && p.id === id);
      if (!updated) return dialog.close();
      main.replaceChildren();
      view(dialog, main, updated);
      dialog.scrollTop = 0;
      if (scrollToComments) main.lastElementChild.scrollIntoView({ block: 'end' });
    }
    const login = () => open('auth', null, state => refresh(state));
    const send = async (action, data) => {
      const state = await window.boardUI.send(action, { id, ...data });
      refresh(state, action === 'comment');
    };
    const tags = el('div', null, 'bd-row');
    tags.append(el('small', `#${id} · ${types[post.type]}`), el('span', statuses[post.status], 'bd-tag'));
    if (post.pinned) tags.append(el('small', 'Закреплено'));
    if (demo) tags.append(el('small', 'Демо · только чтение'));
    main.append(tags, el('h2', post.title), meta(post), el('p', post.body));
    if (post.type === 'bug') {
      for (const [key, label] of Object.entries({
        bugVersion: 'Версия скрипта', steps: 'Шаги для воспроизведения',
        expected: 'Ожидаемое поведение', actual: 'Фактическое поведение'
      })) {
        if (post[key]) main.append(el('strong', label), el('p', post[key]));
      }
    }
    if (!demo && post.image) main.append(screenshot(post));
    if (post.version) main.append(el('strong', 'Версия обновления · ' + post.version));
    if (reply) {
      const answer = el('article', null, 'bd-dev');
      answer.append(el('strong', 'Ответ разработчика · ' + statuses[reply.status]), meta(reply), el('p', reply.reply));
      main.append(answer);
    }
    if (demo) main.append(el('small', 'Голосов · ' + post.votes));
    else {
      const actions = el('div', null, 'bd-row');
      const vote = button('', user ? async () => {
        vote.disabled = true;
        error.textContent = '';
        try {
          const state = await window.boardUI.send('vote', { id });
          const next = state.posts.find(p => !p.demo && p.id === id);
          if (next) updateVote(next);
        } catch (err) {
          error.textContent = err.message;
        } finally {
          vote.disabled = false;
        }
      } : login);
      function updateVote(current) {
        vote.textContent = (current.voted ? 'Снять голос' : 'Поддержать') + ' · ' + current.votes;
        vote.setAttribute('aria-pressed', !!current.voted);
      }
      updateVote(post);
      actions.append(vote);
      if (user?.name === post.author) actions.append(button('Редактировать', () => open('edit', post, refresh)));
      const error = el('div', null, 'bd-error');
      error.setAttribute('role', 'alert');
      main.append(actions, error);
      if (user?.dev) moderation(main, post, send);
    }
    if (history.length) historyPanel(main, latest);
    main.append(el('h3', 'Комментарии · ' + comments.length));
    for (const comment of comments) {
      const entry = el('article', null, comment.dev ? 'bd-dev' : '');
      if (comment.dev) entry.append(el('strong', 'Разработчик'));
      entry.append(meta(comment), el('p', comment.body));
      main.append(entry);
    }
    if (demo) return;
    if (!user) return main.append(button('Войти, чтобы комментировать', login));
    const form = el('form');
    field(form, 'Ваш комментарий', 'body', '', 1500, 1, 'textarea');
    bind(form, 'Отправить', data => send('comment', data));
    main.append(form);
  }

  /** @param {'auth'|'view'|'edit'|'create'} mode @param {object} [post] */
  function open(mode, post, after) {
    const { user, posts } = window.boardUI.state();
    if (mode === 'view' || mode === 'edit') {
      if (!post) return;
      if (!post.demo) post = posts.find(p => !p.demo && p.id === post.id) || post;
      if (mode === 'edit' && (post.demo || (user && user.name !== post.author))) mode = 'view';
    }
    if (!user && (mode === 'create' || mode === 'edit')) {
      return open('auth', null, () => open(mode, post, after));
    }
    const titles = { auth: 'Аккаунт', create: 'Новая публикация', edit: 'Редактирование', view: 'Публикация' };
    const dialog = el('dialog', null, 'boardDialog');
    dialog.dataset.mode = mode;
    dialog.setAttribute('aria-label', titles[mode]);
    const top = el('div', null, 'bd-top');
    const close = button('×', () => dialog.close(), 'bd-close');
    close.setAttribute('aria-label', 'Закрыть');
    top.append(el('strong', titles[mode]), close);
    const main = el('div', null, 'bd-content');
    dialog.append(top, main);
    dialog.addEventListener('close', () => dialog.remove(), { once: true });
    if (mode === 'auth') auth(dialog, main, after);
    else if (mode === 'view') view(dialog, main, post);
    else editor(dialog, main, mode === 'edit' ? post : null, after);
    document.body.append(dialog);
    dialog.showModal();
  }

  window.boardDialog = (mode, post) => open(mode, post);
})();
