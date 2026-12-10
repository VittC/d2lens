/* Offline localization. English text is the stable message key. API identifiers,
 * raw frames, timestamps and measurements are never rewritten. */
'use strict';
const I18n = (() => {
  const languages = ['en', 'it', 'fr', 'de', 'es'];
  let language = 'en';
  try { const saved = localStorage.getItem('td5.language'); if (languages.includes(saved)) language = saved; } catch (_) {}
  try { const chosen=new URL(location.href).searchParams.get('lang'); if(languages.includes(chosen)) { language=chosen; try { localStorage.setItem('td5.language',language); } catch (_) {} } } catch (_) {}
  const dictionary = TD5_LOCALES[language];
  const escape = s => s.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
  const word = c => !!c && /[\p{L}\p{N}_]/u.test(c);
  const format = /%(?:\d+\$)?[-+ #0]*\d*(?:\.\d+)?(?:hh|ll|[hljztL])?[diuoxXfFeEgGcs]/g;
  const keys = Object.keys(dictionary).sort((a,b) => b.length-a.length);
  // Longest phrases win. Replacement output is never fed back into the matcher.
  const phrases = keys.filter(k => !k.includes('%'));
  const phrasePattern = new RegExp(phrases.map(escape).join('|'), 'gu');
  const templates = keys.filter(k => k.includes('%')).map(key => {
    const slots = [...key.matchAll(format)];
    let last = 0, expression = '';
    for (const slot of slots) {
      expression += escape(key.slice(last, slot.index));
      const spec = slot[0].slice(-1);
      expression += spec==='s' ? '(.+?)' : spec==='c' ? '(.)' : /[xX]/.test(spec) ? '([0-9A-Fa-f]+)' : '([-+0-9.eE]+)';
      last = slot.index + slot[0].length;
    }
    expression += escape(key.slice(last));
    return {key, regex: new RegExp('^'+expression+'$', 'u')};
  });
  function t(value, depth=0) {
    const text = String(value ?? '');
    if (language === 'en' || !text || depth>4) return text;
    if (Object.hasOwn(dictionary, text)) return dictionary[text];
    // Log prefixes are timestamps; only translate the message after them.
    const stamped = text.match(/^(\d+\.\d{3} )([\s\S]*)$/);
    if (stamped) return stamped[1] + t(stamped[2], depth+1);
    for (const item of templates) {
      const match = text.match(item.regex);
      if (!match) continue;
      let i=1;
      return dictionary[item.key].replace(format, () => t(match[i++], depth+1));
    }
    return text.replace(phrasePattern, (key, offset) => {
      if (word(key[0]) && word(text[offset-1])) return key;
      if (word(key[key.length-1]) && word(text[offset+key.length])) return key;
      return dictionary[key];
    });
  }
  const translated = new WeakMap();
  function localize(root=document.body) {
    if (!root || !document.createTreeWalker) return;
    const walker=document.createTreeWalker(root, NodeFilter.SHOW_TEXT);
    while(walker.nextNode()) {
      const node=walker.currentNode;
      if (node.parentElement?.closest('script,style,code,pre,select,[data-no-i18n]')) continue;
      if (translated.get(node)===node.nodeValue) continue;
      const original=node.nodeValue;
      const normalized=original.replace(/\s+/g,' ').trim();
      if (!normalized) continue;
      const result=t(normalized);
      node.nodeValue=original.match(/^\s*/)[0]+result+original.match(/\s*$/)[0];
      translated.set(node,node.nodeValue);
    }
    for(const element of root.querySelectorAll('[title],[aria-label],[placeholder]')) {
      if(element.closest('[data-no-i18n]')) continue;
      for(const attr of ['title','aria-label','placeholder']) {
        if(element.hasAttribute(attr)) element.setAttribute(attr,t(element.getAttribute(attr)));
      }
    }
  }
  function initialize() {
    document.documentElement.lang=language;
    const select=document.getElementById('languageSelect');
    if(select) {
      select.value=language;
      select.addEventListener('change',()=>{
        if(!languages.includes(select.value)) return;
        try { localStorage.setItem('td5.language',select.value); } catch (_) {
          // Storage may be disabled; the query parameter is a reload fallback.
        }
        const url=new URL(location.href);url.searchParams.set('lang',select.value);location.replace(url);
      });
    }
    localize();
  }
  // A URL selection also works in privacy modes where persistent storage is blocked.
  // Language selection is resolved before constructing the dictionary (see bootstrap).
  return {t, localize, initialize, language, languages};
})();
function td5Confirm(text) { return confirm(I18n.t(text)); }
function td5Alert(text) { return alert(I18n.t(text)); }
