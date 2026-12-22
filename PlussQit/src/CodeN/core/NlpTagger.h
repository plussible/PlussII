// Part-of-speech tags and named entities for English text.
//
// The tagger works from a closed-class lexicon (determiners, prepositions,
// pronouns, auxiliaries, conjunctions), the word lists and inflection rules of the
// lemmatizer, and a short list of context rules. Tags are Penn Treebank tags.
#pragma once

#include "CodeN/native/cpu/TextKernels.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace pluss::coden::tagger {

namespace detail {

inline bool is_upper(char c) { return c >= 'A' && c <= 'Z'; }
inline bool is_lower(char c) { return c >= 'a' && c <= 'z'; }
inline bool is_digit(char c) { return c >= '0' && c <= '9'; }

inline const ::std::unordered_map<::std::string_view, ::std::string_view>& closed_class() {
  static const ::std::unordered_map<::std::string_view, ::std::string_view> table = [] {
    ::std::unordered_map<::std::string_view, ::std::string_view> m;
    auto add = [&](::std::string_view tag, ::std::initializer_list<::std::string_view> words) {
      for (const auto w : words) m.emplace(w, tag);
    };
    add("DT", {"the", "a", "an", "this", "that", "these", "those", "each", "every", "some", "any", "no", "all", "both", "another", "either", "neither", "such", "many", "much", "few", "several"});
    add("IN", {"of", "in", "on", "at", "by", "for", "with", "from", "into", "over", "under", "about", "after", "before", "between", "through", "during", "without", "against", "among", "within", "upon", "across", "toward", "towards", "until", "since", "as", "than", "via", "per", "above", "below", "behind", "beside", "beyond", "despite", "inside", "outside", "onto", "off", "around", "along", "near", "unlike", "like", "if", "because", "while", "whether", "although", "though", "unless", "whereas", "once"});
    add("CC", {"and", "or", "but", "nor", "plus"});
    add("PRP", {"i", "you", "he", "she", "it", "we", "they", "me", "him", "us", "them", "myself", "yourself", "himself", "herself", "itself", "ourselves", "themselves", "one", "someone", "something", "anyone", "anything", "everyone", "everything", "nobody", "nothing"});
    add("PRP$", {"my", "your", "his", "her", "its", "our", "their"});
    add("WP", {"who", "whom", "what"});
    add("WDT", {"which", "whatever", "whichever"});
    add("WP$", {"whose"});
    add("WRB", {"when", "where", "why", "how", "whenever", "wherever"});
    add("MD", {"can", "could", "will", "would", "shall", "should", "may", "might", "must", "ca", "wo"});
    add("EX", {"there"});
    add("TO", {"to"});
    add("RB", {"not", "n't", "very", "also", "just", "only", "even", "still", "already", "always", "never", "often", "sometimes", "again", "here", "now", "then", "too", "quite", "rather", "almost", "ever", "perhaps", "maybe", "however", "therefore", "thus", "instead", "otherwise", "yet", "soon", "later", "today", "tomorrow", "yesterday", "together", "away", "back", "down", "up", "out", "far", "well", "so", "indeed", "nearly", "mostly", "mainly", "usually", "simply"});
    add("UH", {"yes", "no", "oh", "hello", "hi", "please", "thanks", "ok", "okay"});
    add("VBZ", {"is", "has", "does", "'s"});
    add("VBP", {"am", "are", "have", "do", "'re", "'ve"});
    add("VBD", {"was", "were", "had", "did"});
    add("VB", {"be"});
    add("VBN", {"been"});
    add("VBG", {"being", "having", "doing"});
    add("JJ", {"other", "same", "own", "new", "old", "good", "bad", "great", "small", "large", "big", "long", "high", "low", "first", "last", "next", "different", "possible", "available", "important", "able"});
    add("JJR", {"more", "less", "better", "worse", "fewer"});
    add("JJS", {"most", "least", "best", "worst"});
    add("RP", {});
    return m;
  }();
  return table;
}

// Given names that are also ordinary English words or are common enough to expect at the start of a sentence.
inline bool is_given_name(::std::string_view w) {
  static const ::std::unordered_set<::std::string_view> k = {
      "alice", "bob", "carol", "dave", "david", "eve", "frank", "grace", "henry", "ivan", "jack", "james", "john", "jane", "kate", "mary", "mark", "mike", "nancy", "oliver", "paul", "peter", "rachel", "sam", "sarah", "tom", "tim", "victor", "wendy", "will", "william", "yaw", "kofi", "kwame", "kwasi", "kojo", "ama", "akua", "abena", "efua", "yaa", "adwoa", "angela", "barack", "emmanuel", "anna", "ben", "charlie", "daniel", "emma", "george", "harry", "isaac", "jim", "joe", "julia", "kevin", "laura", "lucy", "michael", "nick", "olivia", "rose", "steve", "susan", "tony", "ann", "bill", "chris", "dan", "don", "ed", "fred", "gary", "hank", "jerry", "larry", "pat", "ray", "rick", "sue", "ted", "art", "amy", "ava", "ian", "joy", "max", "ron", "ruth", "sean", "vera", "mark", "may", "april", "june", "jason", "robert", "richard", "thomas", "charles", "joseph", "elizabeth", "jennifer", "linda", "patricia", "barbara", "margaret", "maria", "jose", "juan", "carlos", "ahmed", "mohamed", "ali", "omar", "fatima", "li", "wang", "zhang", "kim", "park", "lee"};
  return k.count(w) != 0;
}

// Closed-class tags for which a capital letter inside a sentence does not make a name.
inline bool keeps_tag_when_capitalised(::std::string_view tag) {
  return tag == "DT" || tag == "IN" || tag == "CC" || tag == "PRP" || tag == "PRP$" || tag == "WP" || tag == "WDT" || tag == "WP$" || tag == "WRB" || tag == "MD" || tag == "EX" || tag == "TO" || tag == "UH";
}

inline bool is_number_word(::std::string_view w) {
  static const ::std::unordered_set<::std::string_view> k = {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve", "twenty", "thirty", "forty", "fifty", "hundred", "thousand", "million", "billion", "trillion", "dozen"};
  return k.count(w) != 0;
}

inline bool is_numeric(::std::string_view w) {
  bool digit = false;
  for (const char c : w) {
    if (is_digit(c)) digit = true;
    else if (c != ',' && c != '.' && c != '-' && c != '+' && c != '%' && c != '$') return false;
  }
  return digit;
}

inline bool is_nominal_tag(::std::string_view t) { return t == "NN" || t == "NNS" || t == "NNP" || t == "NNPS"; }
inline bool is_aux_have(::std::string_view w) { return w == "have" || w == "has" || w == "had" || w == "having" || w == "'ve"; }
inline bool is_aux_be(::std::string_view w) { return w == "be" || w == "is" || w == "are" || w == "was" || w == "were" || w == "been" || w == "being" || w == "am" || w == "'re" || w == "'s"; }

inline ::std::string lower_word(::std::string_view w) {
  ::std::string out(w);
  for (auto& c : out) c = static_cast<char>(::std::tolower(static_cast<unsigned char>(c)));
  return out;
}

struct Word {
  ::std::string text;
  ::std::string lower;
  bool sentence_start = false;
  ::std::string tag;
};

// Words of one cell with their sentence-start flags.
inline ::std::vector<Word> words_of(::std::string_view s) {
  ::std::vector<Word> out;
  bool start = true;
  for (const auto& [b, n] : ::pluss::coden::native::cpu::split_nlp_token_spans(s, true)) {
    const ::std::string_view tok = s.substr(b, n);
    const bool punct_only = n == 1 && !::std::isalnum(static_cast<unsigned char>(tok[0])) && static_cast<unsigned char>(tok[0]) < 0x80;
    if (punct_only) {
      if (tok == "." || tok == "!" || tok == "?") start = true;
      continue;
    }
    Word w;
    w.text = ::std::string(tok);
    w.lower = lower_word(tok);
    w.sentence_start = start;
    start = false;
    out.push_back(::std::move(w));
  }
  return out;
}

inline bool known_common_word(const ::std::string& lower) {
  if (closed_class().count(lower)) return true;
  const auto f = ::pluss::coden::native::cpu::analyze_word_forms(lower);
  return f.noun || f.verb || f.adj || f.adv || f.plural || f.v3sg || f.vpast || f.ving || f.comp || f.sup;
}

}  // namespace detail

// Penn Treebank tags for the words of one cell, as "word/TAG".
inline ::std::vector<::std::string> pos_tags(::std::string_view s) {
  using namespace detail;
  auto words = words_of(s);
  const ::std::size_t n = words.size();
  for (::std::size_t i = 0; i < n; ++i) {
    Word& w = words[i];
    const ::std::string prev_tag = i > 0 && !w.sentence_start ? words[i - 1].tag : ::std::string();
    const ::std::string_view prev_word = i > 0 && !w.sentence_start ? ::std::string_view(words[i - 1].lower) : ::std::string_view();
    const auto next_forms = [&]() {
      if (i + 1 >= n || words[i + 1].sentence_start) return ::pluss::coden::native::cpu::WordForms{};
      return ::pluss::coden::native::cpu::analyze_word_forms(words[i + 1].lower);
    };
    // Is the previous word an auxiliary (possibly with adverbs in between)?
    const auto aux_before = [&](bool (*pred)(::std::string_view)) {
      for (::std::size_t k = i; k > 0 && !words[k].sentence_start; --k) {
        const auto& pw = words[k - 1];
        if (pred(pw.lower)) return true;
        if (pw.tag != "RB") return false;
      }
      return false;
    };
    const ::std::string& lw = w.lower;
    const auto cc = closed_class().find(lw);
    // Numbers.
    if (is_numeric(lw) || is_number_word(lw)) { w.tag = "CD"; continue; }
    // Proper nouns: a capital that is not explained by the start of a sentence.
    const bool capital = is_upper(w.text[0]);
    const bool all_caps = w.text.size() > 1 && ::std::all_of(w.text.begin(), w.text.end(), [](char c) { return is_upper(c) || is_digit(c) || c == '.'; });
    const bool plain_closed = cc != closed_class().end() && keeps_tag_when_capitalised(cc->second);
    if (capital && !w.sentence_start && !plain_closed) { w.tag = (all_caps || !(lw.size() > 3 && lw.back() == 's' && known_common_word(lw.substr(0, lw.size() - 1)))) ? "NNP" : "NNPS"; continue; }
    if (capital && w.sentence_start && cc == closed_class().end() && (!known_common_word(lw) || is_given_name(lw))) { w.tag = "NNP"; continue; }
    if (all_caps && cc == closed_class().end()) { w.tag = "NNP"; continue; }
    // Closed-class words.
    if (cc != closed_class().end()) {
      ::std::string tag(cc->second);
      if (lw == "that") tag = is_nominal_tag(prev_tag) ? "WDT" : ((w.sentence_start || prev_tag == "IN" || prev_tag == "CC") ? "DT" : "IN");
      if (lw == "to") {
        const bool noun_next = i + 1 < n && !words[i + 1].sentence_start && (closed_class().count(words[i + 1].lower) ? (closed_class().at(words[i + 1].lower) == "DT" || closed_class().at(words[i + 1].lower) == "PRP$") : (is_upper(words[i + 1].text[0]) || is_numeric(words[i + 1].lower) || (next_forms().noun && !next_forms().verb)));
        tag = noun_next ? "IN" : "TO";
      }
      if (lw == "no" || lw == "yes") tag = lw == "no" && i + 1 < n ? "DT" : "UH";
      if (lw == "once") tag = "RB";
      if (lw == "so") tag = (i + 1 < n && (closed_class().count(words[i + 1].lower) ? closed_class().at(words[i + 1].lower) == "RB" : (next_forms().adj || next_forms().adv))) ? "RB" : (i + 1 < n && !words[i + 1].sentence_start && closed_class().count(words[i + 1].lower) && (closed_class().at(words[i + 1].lower) == "DT" || closed_class().at(words[i + 1].lower) == "PRP" || closed_class().at(words[i + 1].lower) == "EX") ? "IN" : "RB");
      if (lw == "like" && (prev_tag == "NN" || prev_tag == "NNS" || prev_tag == "PRP" || prev_tag == "TO" || prev_tag == "MD")) tag = (prev_tag == "TO" || prev_tag == "MD" || prev_tag == "PRP") ? "VB" : "IN";
      if (lw == "back" || lw == "up" || lw == "down" || lw == "out" || lw == "off" || lw == "away") tag = (is_aux_be(prev_word) || is_nominal_tag(prev_tag) || prev_tag == "PRP") && lw != "back" ? "RP" : (prev_tag == "DT" || prev_tag == "JJ" ? "NN" : "RB");
      if (lw == "one" && (prev_tag == "DT" || prev_tag == "IN")) tag = "CD";
      if (lw == "well" && (prev_tag == "DT" || prev_tag == "JJ")) tag = "NN";
      if (lw == "last" || lw == "next" || lw == "first") tag = "JJ";
      if (lw == "own") tag = "JJ";
      if ((lw == "new" || lw == "old" || lw == "good" || lw == "bad" || lw == "great" || lw == "small" || lw == "large" || lw == "big" || lw == "long" || lw == "high" || lw == "low") ) tag = "JJ";
      if (lw == "have" && (prev_tag == "TO" || prev_tag == "MD")) tag = "VB";
      if (lw == "do" && (prev_tag == "TO" || prev_tag == "MD")) tag = "VB";
      if (lw == "have" && (prev_tag == "NNS" || prev_tag == "PRP" || prev_tag == "NNP")) tag = "VBP";
      if (tag == "VBN" || tag == "VBG" || tag == "VBD" || tag == "VB" || tag == "VBP" || tag == "VBZ") { w.tag = tag; continue; }
      w.tag = tag;
      continue;
    }
    const auto f = ::pluss::coden::native::cpu::analyze_word_forms(lw);
    const bool after_det = prev_tag == "DT" || prev_tag == "PRP$" || prev_tag == "WP$" || prev_tag == "CD";
    const bool after_prep = prev_tag == "IN";
    const bool after_adj = prev_tag == "JJ" || prev_tag == "JJR" || prev_tag == "JJS";
    const bool after_inf = prev_tag == "TO" || prev_tag == "MD";
    const bool after_subj = prev_tag == "PRP" || prev_tag == "NNS" || prev_tag == "NNP" || prev_tag == "NNPS" || prev_tag == "WP" || prev_tag == "WDT" || prev_tag == "EX";
    const bool after_noun = prev_tag == "NN";
    const bool have_before = aux_before(is_aux_have);
    const bool be_before = aux_before(is_aux_be);
    const auto nf = next_forms();
    const bool next_nominal = nf.noun || nf.plural;

    ::std::string tag;
    const bool ly = lw.size() > 3 && lw.ends_with("ly") && !f.noun;
    if (ly) tag = "RB";
    else if (f.ving && !f.noun && !f.adj) {
      tag = (after_det || after_adj) ? "NN" : "VBG";
      if (after_det && next_nominal) tag = "JJ";
    } else if (f.ving) {
      if (after_det || after_adj) tag = next_nominal ? "JJ" : "NN";
      else if (after_prep && !be_before) tag = "VBG";
      else tag = "VBG";
    } else if (f.vpast) {
      if (have_before || be_before) tag = "VBN";
      else if (after_det || after_adj) tag = "VBN";
      else if (prev_tag == "CC" && i >= 2 && (words[i - 2].tag == "VBD" || words[i - 2].tag == "VBN")) tag = words[i - 2].tag;
      else if (after_subj || after_noun) tag = "VBD";
      else tag = "VBN";
    } else if (f.verb && !f.plural && !f.v3sg && !f.vpast && !f.ving && !after_det && !after_adj && !after_prep && !after_subj && !after_noun && !after_inf &&
               ((w.sentence_start && i + 1 < n && !words[i + 1].sentence_start && (closed_class().count(words[i + 1].lower) ? (closed_class().at(words[i + 1].lower) == "DT" || closed_class().at(words[i + 1].lower) == "PRP$" || closed_class().at(words[i + 1].lower) == "IN" || closed_class().at(words[i + 1].lower) == "TO" || closed_class().at(words[i + 1].lower) == "PRP") : false)) ||
                (i >= 2 && prev_tag == "CC" && (words[i - 2].tag == "VB" || words[i - 2].tag == "VBP")))) {
      tag = "VB";
    } else if (after_inf) {
      tag = f.verb || (!f.noun && !f.adj) ? "VB" : (f.noun ? "VB" : "VB");
    } else if (f.plural && f.v3sg) {
      const bool next_aux = i + 1 < n && !words[i + 1].sentence_start && (closed_class().count(words[i + 1].lower) ? (closed_class().at(words[i + 1].lower).starts_with("VB") || closed_class().at(words[i + 1].lower) == "MD") : false);
      const bool at_end = i + 1 >= n || words[i + 1].sentence_start;
      if (after_det || after_adj || after_prep) tag = "NNS";
      else if (after_subj || after_noun) tag = (next_aux || at_end) && !after_subj ? "NNS" : "VBZ";
      else if (w.sentence_start) tag = (!at_end && !next_aux) ? "VBZ" : "NNS";
      else if (prev_tag.starts_with("VB") || prev_tag == "MD" || prev_tag == "TO" || prev_tag == "RP" || prev_tag == "WP") tag = "NNS";
      else tag = !next_aux ? "VBZ" : "NNS";
    } else if (f.plural) {
      tag = "NNS";
    } else if (f.v3sg && !f.noun) {
      tag = "VBZ";
    } else if (f.comp) {
      tag = (after_det && next_nominal) ? "JJ" : "JJR";
      if (lw == "other") tag = "JJ";
    } else if (f.sup) {
      tag = "JJS";
    } else if (f.noun || f.verb || f.adj || f.adv) {
      const bool nounish = f.noun;
      const bool verbish = f.verb;
      if (after_det || after_adj) {
        if (f.adj && (next_nominal || !nounish)) tag = "JJ";
        else if (nounish) tag = "NN";
        else tag = f.adj ? "JJ" : "NN";
      } else if (after_prep) {
        tag = nounish ? (f.adj && next_nominal ? "JJ" : "NN") : (f.adj ? "JJ" : (f.adv ? "RB" : "NN"));
      } else if (after_subj && verbish && !(nounish && next_nominal && false)) {
        tag = (prev_tag == "NNS" || prev_tag == "NNPS" || (prev_tag == "PRP" && lw != "it") ) ? "VBP" : (prev_tag == "PRP" ? "VBP" : "VBP");
        if (prev_tag == "NNP" || (prev_tag == "PRP" && (prev_word == "he" || prev_word == "she" || prev_word == "it"))) tag = "VBZ";
        if (prev_tag == "NNP" || prev_word == "he" || prev_word == "she" || prev_word == "it") tag = lw.ends_with("s") ? "VBZ" : "VBP";
      } else if (f.adj && !nounish && !verbish) {
        tag = "JJ";
      } else if (f.adv && !nounish && !verbish && !f.adj) {
        tag = "RB";
      } else if (nounish) {
        tag = f.adj && next_nominal ? "JJ" : "NN";
      } else if (verbish) {
        tag = prev_tag.empty() || prev_tag == "CC" || prev_tag == "," ? "VB" : "VBP";
      } else {
        tag = "JJ";
      }
    } else {
      // A word the lists do not know: judge by its ending.
      const auto ends = [&](::std::string_view e) { return lw.size() > e.size() + 1 && lw.ends_with(e); };
      if (ends("ing")) tag = after_det ? "NN" : "VBG";
      else if (ends("ed")) tag = (have_before || be_before) ? "VBN" : (after_det || after_adj ? "JJ" : "VBD");
      else if (ends("ly")) tag = "RB";
      else if (ends("ous") || ends("ful") || ends("ive") || ends("able") || ends("ible") || ends("less") || ends("ic") || ends("al")) tag = "JJ";
      else if (ends("s") && !ends("ss") && !ends("us") && !ends("is")) tag = after_subj && !after_det ? "VBZ" : "NNS";
      else tag = "NN";
    }
    w.tag = tag;
  }
  ::std::vector<::std::string> out;
  out.reserve(n);
  for (const auto& w : words) out.push_back(w.text + "/" + w.tag);
  return out;
}

// Names of people, places and organisations in one cell: runs of capitalised words
// (joined by "of", "de", "van", "von", "the" inside a name), without the sentence's
// first word when that word is an ordinary word, without months and weekdays.
inline ::std::vector<::std::string> named_entities(::std::string_view s) {
  using namespace detail;
  static const ::std::unordered_set<::std::string_view> kCalendar = {"january", "february", "march", "april", "may", "june", "july", "august", "september", "october", "november", "december", "monday", "tuesday", "wednesday", "thursday", "friday", "saturday", "sunday"};
  static const ::std::unordered_set<::std::string_view> kTitles = {"dr", "mr", "mrs", "ms", "prof", "sir", "president", "professor"};
  static const ::std::unordered_set<::std::string_view> kJoin = {"of", "de", "van", "von", "der", "la", "le", "del", "da", "bin", "al"};
  const auto words = words_of(s);
  ::std::vector<::std::string> out;
  const ::std::size_t n = words.size();
  const auto is_name_word = [&](::std::size_t i) {
    const Word& w = words[i];
    if (w.text.empty() || !is_upper(w.text[0])) return false;
    if (kCalendar.count(w.lower)) return false;
    if (w.sentence_start && !is_given_name(w.lower) && (closed_class().count(w.lower) || known_common_word(w.lower))) return false;
    const auto cl = closed_class().find(w.lower);
    if (cl != closed_class().end() && keeps_tag_when_capitalised(cl->second) && !w.sentence_start) return false;
    return true;
  };
  ::std::size_t i = 0;
  while (i < n) {
    if (!is_name_word(i)) { ++i; continue; }
    ::std::size_t j = i + 1;
    while (j < n) {
      if (is_name_word(j) && !words[j].sentence_start) { ++j; continue; }
      if (kJoin.count(words[j].lower) && j + 1 < n && is_name_word(j + 1) && !words[j + 1].sentence_start) { j += 2; continue; }
      break;
    }
    // Drop a leading title ("Dr. Smith" is the person Smith).
    ::std::size_t b = i;
    const auto is_title = [&](::std::size_t k) {
      ::std::string t = words[k].lower;
      while (!t.empty() && t.back() == '.') t.pop_back();
      return kTitles.count(t) != 0;
    };
    while (b + 1 < j && is_title(b)) ++b;
    if (!(b + 1 == j && is_title(b))) {
      ::std::string name;
      for (::std::size_t k = b; k < j; ++k) {
        if (!name.empty()) name += ' ';
        name += words[k].text;
      }
      while (!name.empty() && name.back() == '.') name.pop_back();
      if (name.size() > 1) out.push_back(::std::move(name));
    }
    i = j;
  }
  return out;
}

}  // namespace pluss::coden::tagger
