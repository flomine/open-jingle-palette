// Small enhancements of the website. Every page works without them.
(function () {
  'use strict';

  // The system of the visitor, to offer the right file first.
  function system() {
    var agent = navigator.userAgent || '';
    var platform = (navigator.userAgentData && navigator.userAgentData.platform) || navigator.platform || '';
    if (/android|iphone|ipad|ipod/i.test(agent)) return null;
    if (/win/i.test(platform + agent)) return 'windows';
    if (/mac/i.test(platform)) return 'macos';
    if (/linux|x11|cros/i.test(platform + agent)) return 'linux';
    return null;
  }

  var me = system();
  var cta = document.getElementById('cta');
  if (cta && me) {
    var files = JSON.parse(cta.dataset.downloads || '{}');
    var wanted = files[me];
    if (wanted) {
      cta.href = wanted.url;
      cta.textContent = cta.dataset.template.replace('{os}', wanted.os);
      var note = document.getElementById('cta-note');
      if (note) note.textContent = wanted.name + ' (' + wanted.size + ')';
    }
  }
  document.querySelectorAll('[data-platform]').forEach(function (box) {
    if (box.dataset.platform === me) {
      box.classList.add('recommended');
      box.parentNode.insertBefore(box, box.parentNode.firstChild);
    }
  });

  // Search in the guide: the index of the language is loaded on first use.
  var input = document.getElementById('search');
  var results = document.getElementById('results');
  if (!input || !results) return;
  var index = null;

  function fold(text) {
    return text.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g, '');
  }

  function load(then) {
    if (index) return then();
    fetch(input.dataset.index).then(function (response) { return response.json(); }).then(function (data) {
      index = data.map(function (entry) {
        entry.headFolded = fold(entry.h);
        entry.textFolded = fold(entry.x);
        return entry;
      });
      then();
    });
  }

  function show(entries) {
    results.textContent = '';
    if (!entries.length) {
      var none = document.createElement('p');
      none.textContent = input.dataset.none;
      results.appendChild(none);
    }
    entries.forEach(function (entry) {
      var link = document.createElement('a');
      link.href = input.dataset.base + entry.u;
      var title = document.createElement('b');
      title.textContent = entry.h;
      var where = document.createElement('small');
      where.textContent = entry.p;
      link.appendChild(title);
      link.appendChild(where);
      results.appendChild(link);
    });
    results.classList.add('open');
  }

  function search() {
    // Long words are compared by their beginning, so that plurals and verb endings still match.
    var words = fold(input.value).split(/\s+/).filter(Boolean).map(function (word) {
      return word.length >= 6 ? word.slice(0, word.length - 2) : word;
    });
    if (!words.length) { results.classList.remove('open'); return; }
    var scored = [];
    index.forEach(function (entry) {
      var score = 0;
      for (var i = 0; i < words.length; i++) {
        var inHead = entry.headFolded.indexOf(words[i]) >= 0;
        var inText = entry.textFolded.indexOf(words[i]) >= 0;
        if (!inHead && !inText) return;
        score += inHead ? 10 : 1;
      }
      scored.push([score, entry]);
    });
    scored.sort(function (a, b) { return b[0] - a[0]; });
    show(scored.slice(0, 8).map(function (pair) { return pair[1]; }));
  }

  input.addEventListener('input', function () { load(search); });
  input.addEventListener('focus', function () { load(function () {}); });
  document.addEventListener('click', function (event) {
    if (!results.contains(event.target) && event.target !== input) results.classList.remove('open');
  });
  document.addEventListener('keydown', function (event) {
    if (event.key === 'Escape') results.classList.remove('open');
  });
})();

// No moving picture for those who asked their system for less motion; they can still start it.
if (window.matchMedia("(prefers-reduced-motion: reduce)").matches) {
  document.querySelectorAll(".demo video").forEach(function (video) {
    video.removeAttribute("autoplay");
    video.pause();
  });
}
