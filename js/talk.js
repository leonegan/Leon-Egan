/* Gaffer — how people talk back. Replies depend on personality, mood and the situation. */
(function (root) {
  'use strict';
  const E = root.Engine || require('./people.js');
  const { seeded, clamp } = E;

  // LINES[situation][tone] — tone is pos / neu / neg
  const LINES = {
    unhappy: {
      pos: ['Thanks, boss. That is all I wanted to hear.', 'Okay. I will be ready when you call me.', 'Fair enough. I will prove I deserve it.', 'That means a lot. I will not let you down.', 'Right. I will work even harder this week.', 'Good. I just want to help the team.'],
      neu: ['I hear you. We will see what happens.', 'Fine. But I want to play, boss.', 'Okay. I will keep my head down for now.', 'If that is how you see it.', 'I will think about what you said.', 'Let us see how the next few weeks go.'],
      neg: ['This is not what I was promised when I signed.', 'Then maybe I should be playing somewhere else.', 'I am wasting my best years on the bench.', 'You are making a big mistake, boss.', 'My agent will hear about this.', 'I did not come here to sit and watch.']
    },
    contract: {
      pos: ['Brilliant. I am staying — this is my club.', 'Where do I sign? I am delighted.', 'Thanks for believing in me, boss.', 'Great news. My family loves it here.', 'That is a fair deal. Let us win things.', 'I am proud to commit my future here.'],
      neu: ['I need to talk to my family first.', 'Okay. My agent will be in touch.', 'Not quite what I hoped, but fine.', 'Let us keep talking.', 'I will think it over this week.', 'We are close. Not there yet.'],
      neg: ['So that is what you think I am worth?', 'Then I will look at my other options.', 'Other clubs value me more than this.', 'I am disappointed. Really disappointed.', 'Fine. I will run my contract down.', 'My agent warned me this would happen.']
    },
    rumour: {
      pos: ['Good to hear. My head is here.', 'I only read the papers for the sport, boss.', 'Thanks. I want to win things here first.', 'That settles it. Back to training.', 'Happy to hear that. I am going nowhere.', 'Good. Let the papers talk.'],
      neu: ['People talk. I just play.', 'I am focused on the next game.', 'My agent handles all that.', 'It is nice to be wanted, but I am here.', 'We will see what the summer brings.', 'No comment from me either.'],
      neg: ['So you would sell me just like that?', 'Clearly I am not part of your plans.', 'Then maybe I should listen to them.', 'That hurts, boss. I gave everything.', 'I will remember this.', 'Fine. My agent can start making calls.']
    },
    discipline: {
      pos: ['You are right. It will not happen again.', 'Fair. I let the lads down.', 'Understood. I will be first in tomorrow.', 'I deserved that. Sorry, boss.', 'No excuses from me.', 'Lesson learned.'],
      neu: ['Okay. Message received.', 'Traffic was bad, but fine.', 'Noted.', 'It was ten minutes, boss. But okay.', 'I hear you.', 'Fine. Can I go now?'],
      neg: ['A fine? For that? You are joking.', 'Other players do worse and nothing happens.', 'This is a witch hunt.', 'I am not a child, boss.', 'Great. Now the whole squad knows.', 'Do what you want. I do not care.']
    },
    praise: {
      pos: ['Thanks, boss. That gives me a lot of confidence.', 'Cheers. The lads made it easy.', 'I am just doing my job, but thank you.', 'That means a lot coming from you.', 'I will keep it going.', 'Great to hear. More to come.'],
      neu: ['Thanks. Next game now.', 'Okay. Good to know.', 'Cheers.', 'Fine, but we still need points.', 'Appreciate it.', 'Let us keep winning.'],
      neg: ['Do not put extra pressure on me, boss.', 'Please do not say that in public.', 'Now everyone will be watching me.', 'I would rather you kept that quiet.', 'That makes me nervous.', 'Let me just play.']
    },
    criticise: {
      pos: ['You are right. I was not good enough.', 'Fair. I will fix it in training.', 'I needed to hear that.', 'Point taken. Watch me next week.', 'Honest feedback. I respect that.', 'I will show you a reaction.'],
      neu: ['Okay. I will look at it.', 'Maybe. It was a tough game.', 'I hear you.', 'We all had a bad day.', 'Noted, boss.', 'Fine.'],
      neg: ['Why me? Look at the others.', 'That is not fair and you know it.', 'Do not single me out, boss.', 'I gave everything out there.', 'Unbelievable. I am done talking.', 'Say that in front of the lads then.']
    },
    teamtalk: {
      pos: ['Come on, lads! Let us go!', 'We can do this. Heads up!', 'You heard the boss. Big effort now.', 'Right, let us turn it around.', 'Focus. Second half is ours.', 'Let us make them suffer.'],
      neu: ['Okay. Let us get on with it.', 'Same again, lads.', 'Stay switched on.', 'Keep it simple.', 'Back out there.', 'Let us see it through.'],
      neg: ['Is he blaming us?', 'That was harsh.', 'We are trying, boss!', 'Shouting will not help.', 'Some of the lads look rattled.', 'Heads are down in here.']
    }
  };
  const BODY = {
    pos: ['He nods and smiles.', 'He shakes your hand firmly.', 'He sits up straight and looks relieved.', 'He gives a thumbs up.', 'He grins.', 'He taps the badge on his chest.'],
    neu: ['He shrugs.', 'He stares at the floor.', 'He nods slowly.', 'His face gives nothing away.', 'He glances at the door.', 'He folds his hands.'],
    neg: ['He folds his arms.', 'He shakes his head.', 'He stands up and walks out.', 'He slams the door on the way out.', 'He looks away, jaw clenched.', 'He mutters something under his breath.']
  };
  const ASSIST = {
    prematch: ['Their full-backs push high. Get it in behind them.', 'They press hard early. Stay calm on the ball.', 'Win the midfield and we win this, gaffer.', 'Set pieces could decide it today.', 'They are tired after midweek. Make them run.', 'Keep it tight for twenty minutes, then go for it.'],
    halftime: ['We are giving the ball away too cheaply.', 'Their number ten has too much space.', 'The lads look tired. Think about changes.', 'Keep doing this and the goal will come.', 'We need more width. Get the wingers on the ball.', 'They are there for the taking, gaffer.'],
    injury: ['That looks bad. I would get him off.', 'The physio wants him off, gaffer.', 'He is limping. We should make a change.', 'Do not risk him. Bring someone on.'],
    fulltime: ['Good result. The lads earned it.', 'Mixed day. Plenty to work on.', 'Disappointing. We need to look at that tape.', 'Big performance. Enjoy it tonight.', 'We were not at it today.', 'A point is a point, gaffer.']
  };
  const OUTLETS = ['The Daily Whistle', 'Matchday Herald', 'Pitchside Weekly', 'The Final Ball', 'Terrace Times', 'Sports Desk Live'];
  const REPORTERS = ['Aoife Brennan', 'Tom Mulligan', 'Sinéad Rourke', 'Darren Kehoe', 'Grace Okoye', 'Marco Valli', 'Niamh Fagan', 'Ben Hartley'];

  function hash(str) { let h = 0; for (const c of str) h = (h * 31 + c.charCodeAt(0)) | 0; return Math.abs(h); }
  function lineCount() {
    const all = new Set();
    for (const s of Object.values(LINES)) for (const t of Object.values(s)) t.forEach((l) => all.add(l));
    Object.values(BODY).forEach((t) => t.forEach((l) => all.add(l)));
    Object.values(ASSIST).forEach((t) => t.forEach((l) => all.add(l)));
    return all.size;
  }

  // How a person reacts: delta to morale, from traits and situation
  function reaction(p, sit, ch, ctx) {
    const t = p.traits || { ambition: 10, loyalty: 10, temper: 10, pro: 10, pressure: 10 };
    const diff = (ctx && ctx.diff) || 0;
    switch (sit) {
      case 'unhappy':
        if (ch === 'promise') return 15 - (t.ambition > 14 ? 3 : 0);
        if (ch === 'earn') return t.pro >= 11 || t.temper <= 8 ? 6 : -10;
        return t.loyalty >= 14 ? -15 : -6;
      case 'contract':
        return ch === 'accept' ? 8 + Math.round(t.loyalty / 5) : -Math.round(18 - t.loyalty / 2);
      case 'rumour':
        if (ch === 'keep') return 6 + Math.round(t.loyalty / 4) - (t.ambition > 15 ? 8 : 0);
        return -Math.round(4 + t.loyalty / 3);
      case 'discipline':
        if (ch === 'fine') return t.pro >= 12 ? -2 : t.temper >= 14 ? -12 : -6;
        if (ch === 'warn') return t.temper >= 16 ? -4 : 0;
        return 0;
      case 'praise':
        return t.pressure <= 5 ? -2 : 6 + (t.ambition > 14 ? 2 : 0);
      case 'criticise':
        if (t.temper >= 14) return -12;
        return t.pro >= 14 ? 3 : -4;
      case 'teamtalk':
        if (ch === 'encourage') return diff < 0 ? 4 + (t.pressure <= 6 ? 2 : 0) : 2;
        if (ch === 'demand') return diff <= 0 ? (t.temper >= 14 ? -3 : 6) : -4;
        return diff > 0 ? 4 : 1;
      default: return 0;
    }
  }

  function talk(p, situation, choice, ctx) {
    const delta = reaction(p, situation, choice, ctx || {});
    const tone = delta > 0 ? 'pos' : delta < 0 ? 'neg' : 'neu';
    const r = seeded(p.id * 97 + hash(situation + '/' + choice));
    const bank = (LINES[situation] || LINES.unhappy)[tone];
    return { line: bank[Math.floor(r() * bank.length)], body: BODY[tone][Math.floor(r() * BODY[tone].length)], delta, tone };
  }

  function journalist(state, round) {
    const r = seeded(state.season * 7 + (round == null ? state.round : round));
    return { name: REPORTERS[Math.floor(r() * REPORTERS.length)], outlet: OUTLETS[Math.floor(r() * OUTLETS.length)] };
  }
  function assistant(state, when, ctx) {
    const bank = ASSIST[when] || ASSIST.prematch;
    let i = (state.round + state.season + (ctx && ctx.diff ? ctx.diff + 3 : 0)) % bank.length;
    if (when === 'fulltime' && ctx) i = ctx.diff > 0 ? (ctx.diff >= 2 ? 3 : 0) : ctx.diff < 0 ? (ctx.diff <= -2 ? 2 : 4) : 5;
    return bank[Math.max(0, i)];
  }
  function leaders(state, club) {
    return E.squadOf(state, club).slice()
      .sort((a, b) => ((b.traits ? b.traits.pro : 10) + b.age + b.apps) - ((a.traits ? a.traits.pro : 10) + a.age + a.apps))
      .slice(0, 3).map((p) => p.id);
  }

  // Wrap world.respond: add a conversation and personality-driven morale change.
  const LABELS = {
    unhappy: { promise: 'I will give you more games.', earn: 'You need to earn your place.', list: 'I am putting you on the transfer list.' },
    contract: { accept: 'We will give you the deal you want.', refuse: 'We cannot offer that right now.' },
    rumour: { keep: 'You are not for sale.', open: 'We will listen to offers.' },
    discipline: { fine: 'You are fined a week of wages.', warn: 'This is your final warning.', ignore: 'Just do not let it happen again.' }
  };
  const origRespond = E.respond;
  E.respond = function (state, msgId, key) {
    const m = state.inbox.find((x) => x.id === msgId);
    const p = m && m.pid != null ? state.players[m.pid] : null;
    const before = p ? p.morale : null;
    const reply = origRespond(state, msgId, key);
    if (m && p && LABELS[m.scenario]) {
      const t = talk(p, m.scenario, key, {});
      // personality replaces the flat morale change
      p.morale = clamp(before + t.delta, 20, 100);
      m.convo = [{ who: 'you', text: LABELS[m.scenario][key] }, { who: 'him', text: t.line, body: t.body }];
      m.face = E.mood(p);
    }
    return reply;
  };

  // Press: name the journalist
  const origPress = E.pressConference;
  E.pressConference = function (state) {
    const q = origPress(state);
    if (q) q.journalist = journalist(state);
    return q;
  };

  // Dressing room: an unhappy leader lowers the morale of his friends (same nationality) by 3.
  function dressingRoom(state) {
    const club = state.clubs[state.userClub];
    const ls = leaders(state, club);
    ls.map((id) => state.players[id]).filter((L) => L.morale < 45).forEach((L) => {
      E.squadOf(state, club).forEach((p) => {
        if (p.id !== L.id && !ls.includes(p.id) && p.nat === L.nat) p.morale = clamp(p.morale - 3, 20, 100);
      });
    });
  }
  const origFinish = E.finishRound;
  E.finishRound = function (state, m) { const out = origFinish(state, m); dressingRoom(state); return out; };

  Object.assign(E, { talk, lineCount, journalist, assistant, leaders, dressingRoom });
  if (typeof module !== 'undefined' && module.exports) module.exports = E;
})(typeof window !== 'undefined' ? window : globalThis);
