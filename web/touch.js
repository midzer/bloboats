/*
    Bloboats - a boat racing game by Blobtrox
    Touch controls of the web version

    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation; either version 2 of the License, or
    (at your option) any later version.
*/

/* The keys in #touch press the game's keys. body.touch shows them, and the
   game chooses by body[data-mode] which ones: see index.html. */
const touchControls = (() => {
	const body = document.body;
	const keys = document.getElementById('touch');
	const form = document.getElementById('ask');
	const field = document.getElementById('ask-text');

	const pointers = new Map(); // the key under each finger, by pointerId
	let send = null;
	let question = null; // {title, maxlen} while the game waits for a text

	const holding = (key) => [...pointers.values()].includes(key);

	/* Moves a finger to a key, or away if that is null. */
	function move(id, key) {
		const old = pointers.get(id);
		if (old === key || (!old && !key)) return;
		pointers.delete(id);
		if (old && !holding(old)) {
			old.classList.remove('held');
			send(+old.dataset.key, 0);
		}
		if (key) {
			if (!holding(key)) {
				key.classList.add('held');
				send(+key.dataset.key, 1);
				navigator.vibrate?.(8);
			}
			pointers.set(id, key);
		}
	}

	function releaseAll() {
		for (const id of [...pointers.keys()]) move(id, null);
	}

	/* Keys that are no longer there can't be let go. */
	function releaseHidden() {
		for (const [id, key] of [...pointers]) {
			if (!key.offsetParent) move(id, null);
		}
	}

	function showQuestion() {
		const open = !!question && body.classList.contains('touch');
		if (open === form.classList.contains('open')) return;
		form.classList.toggle('open', open);
		if (open) {
			document.getElementById('ask-title').textContent = question.title;
			field.maxLength = question.maxlen;
			field.value = '';
			field.focus();
		} else field.blur();
	}

	function useTouch(on) {
		if (on === body.classList.contains('touch')) return;
		if (!on) releaseAll();
		body.classList.toggle('touch', on);
		showQuestion();
	}

	function start(sendKey) {
		send = sendKey;

		keys.addEventListener('pointerdown', (ev) => {
			const key = ev.target.closest('.key');
			if (!key) return;
			ev.preventDefault();
			move(ev.pointerId, key);
		});
		/* A finger may slide to the next key. Beside them it keeps the last one. */
		addEventListener('pointermove', (ev) => {
			if (!pointers.has(ev.pointerId)) return;
			const key = document.elementFromPoint(ev.clientX, ev.clientY)?.closest('#touch .key');
			if (key) move(ev.pointerId, key);
		});
		for (const type of ['pointerup', 'pointercancel']) {
			addEventListener(type, (ev) => move(ev.pointerId, null));
		}
		addEventListener('blur', releaseAll);
		keys.addEventListener('contextmenu', (ev) => ev.preventDefault());

		/* Whoever uses a keyboard needs no keys on the screen, and vice versa.
		   Phones send 229 for what their own keyboards do. */
		addEventListener('pointerdown', (ev) => { if (ev.pointerType === 'touch') useTouch(true); }, true);
		addEventListener('keydown', (ev) => {
			if (ev.isTrusted && ev.keyCode !== 229 && !form.contains(ev.target)) useTouch(false);
		}, true);

		/* The game must not get what is typed here. */
		for (const type of ['keydown', 'keypress', 'keyup']) {
			form.addEventListener(type, (ev) => {
				ev.stopPropagation();
				if (type === 'keydown' && ev.key === 'Escape') answer(false);
			});
		}
		form.addEventListener('submit', (ev) => {
			ev.preventDefault();
			answer(true);
		});
		document.getElementById('ask-cancel').addEventListener('click', () => answer(false));

		useTouch(matchMedia('(pointer: coarse)').matches);
	}

	function answer(ok) {
		if (ok && !field.value.trim()) return;
		Module.answer = {text: field.value, ok};
		question = null;
		showQuestion();
	}

	return {
		start,
		stop() {
			question = null;
			if (send) useTouch(false);
		},
		mode(name) {
			body.dataset.mode = name;
			releaseHidden();
		},
		ask(title, maxlen) {
			question = title ? {title, maxlen} : null;
			showQuestion();
		},
	};
})();
