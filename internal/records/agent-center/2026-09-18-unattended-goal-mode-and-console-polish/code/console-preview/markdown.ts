/**
 * Minimal, dependency-free Markdown parser for console messages.
 *
 * Agent replies are Markdown, but the console used to print them as raw text. This parser keeps
 * the rendering safe by never interpreting raw HTML: every block and inline token is rendered as
 * React text or an element, and link targets must pass `isSafeHref`.
 */

export type MarkdownBlock =
  | { kind: "paragraph"; text: string }
  | { kind: "heading"; level: number; text: string }
  | { kind: "code"; language: string; text: string }
  | { kind: "list"; ordered: boolean; items: string[] }
  | { kind: "quote"; text: string }
  | { kind: "table"; header: string[]; rows: string[][] }
  | { kind: "rule" };

export type InlineToken =
  | { kind: "text"; text: string }
  | { kind: "code"; text: string }
  | { kind: "strong"; text: string }
  | { kind: "em"; text: string }
  | { kind: "link"; href: string; text: string }
  | { kind: "break" };

const FENCE = /^\s{0,3}(```+|~~~+)\s*([\w+-]*)\s*$/;
const HEADING = /^\s{0,3}(#{1,6})\s+(.*?)\s*#*\s*$/;
const RULE = /^\s{0,3}([-*_])\s*(?:\1\s*){2,}$/;
const QUOTE = /^\s{0,3}>\s?(.*)$/;
const BULLET = /^\s*([-*+])\s+(.*)$/;
const ORDERED = /^\s*\d+[.)]\s+(.*)$/;
const TABLE_DIVIDER = /^\s*\|?(\s*:?-{2,}:?\s*\|)+\s*:?-{2,}:?\s*\|?\s*$/;

export function isSafeHref(href: string): boolean {
  return /^(https?:\/\/|mailto:|\/|#)/i.test(href.trim());
}

function splitCells(line: string): string[] {
  const trimmed = line.trim().replace(/^\|/, "").replace(/\|$/, "");
  return trimmed.split("|").map((cell) => cell.trim());
}

function pushParagraph(blocks: MarkdownBlock[], lines: string[]): void {
  if (lines.length === 0) return;
  blocks.push({ kind: "paragraph", text: lines.join("\n") });
  lines.length = 0;
}

/** Parse Markdown into the block list the console renders. */
export function parseMarkdown(source: string): MarkdownBlock[] {
  const lines = source.replace(/\r\n?/g, "\n").split("\n");
  const blocks: MarkdownBlock[] = [];
  const paragraph: string[] = [];
  let index = 0;
  while (index < lines.length) {
    const line = lines[index];
    const fence = FENCE.exec(line);
    if (fence) {
      pushParagraph(blocks, paragraph);
      const marker = fence[1][0];
      const language = fence[2] ?? "";
      const body: string[] = [];
      index += 1;
      while (index < lines.length) {
        const closing = FENCE.exec(lines[index]);
        if (closing && closing[1][0] === marker) {
          index += 1;
          break;
        }
        body.push(lines[index]);
        index += 1;
      }
      blocks.push({ kind: "code", language, text: body.join("\n") });
      continue;
    }
    if (!line.trim()) {
      pushParagraph(blocks, paragraph);
      index += 1;
      continue;
    }
    const heading = HEADING.exec(line);
    if (heading) {
      pushParagraph(blocks, paragraph);
      blocks.push({ kind: "heading", level: heading[1].length, text: heading[2] });
      index += 1;
      continue;
    }
    if (RULE.test(line)) {
      pushParagraph(blocks, paragraph);
      blocks.push({ kind: "rule" });
      index += 1;
      continue;
    }
    const quote = QUOTE.exec(line);
    if (quote) {
      pushParagraph(blocks, paragraph);
      const quoted = [quote[1]];
      index += 1;
      while (index < lines.length) {
        const next = QUOTE.exec(lines[index]);
        if (!next) break;
        quoted.push(next[1]);
        index += 1;
      }
      blocks.push({ kind: "quote", text: quoted.join("\n") });
      continue;
    }
    const bullet = BULLET.exec(line);
    const ordered = ORDERED.exec(line);
    if (bullet || ordered) {
      pushParagraph(blocks, paragraph);
      const isOrdered = ordered !== null;
      const items: string[] = [];
      while (index < lines.length) {
        const item = isOrdered ? ORDERED.exec(lines[index]) : BULLET.exec(lines[index]);
        if (!item) break;
        const text = isOrdered ? item[1] : item[2];
        const continuation: string[] = [text];
        index += 1;
        while (
          index < lines.length &&
          lines[index].trim() &&
          !BULLET.test(lines[index]) &&
          !ORDERED.test(lines[index]) &&
          !FENCE.test(lines[index]) &&
          !HEADING.test(lines[index]) &&
          !QUOTE.test(lines[index])
        ) {
          continuation.push(lines[index].trim());
          index += 1;
        }
        items.push(continuation.join("\n"));
      }
      blocks.push({ kind: "list", ordered: isOrdered, items });
      continue;
    }
    if (line.includes("|") && index + 1 < lines.length && TABLE_DIVIDER.test(lines[index + 1])) {
      pushParagraph(blocks, paragraph);
      const header = splitCells(line);
      const rows: string[][] = [];
      index += 2;
      while (index < lines.length && lines[index].includes("|") && lines[index].trim()) {
        rows.push(splitCells(lines[index]));
        index += 1;
      }
      blocks.push({ kind: "table", header, rows });
      continue;
    }
    paragraph.push(line);
    index += 1;
  }
  pushParagraph(blocks, paragraph);
  return blocks;
}

const INLINE =
  /(`+)([\s\S]*?)\1|\*\*([^*]+)\*\*|__([^_]+)__|\*([^*\n]+)\*|_([^_\n]+)_|\[([^\]]*)\]\(([^()\s]+)\)|(https?:\/\/[^\s<>()]+)/;

/** Tokenize one Markdown span; unsafe link targets stay plain text. */
export function parseInline(source: string): InlineToken[] {
  const tokens: InlineToken[] = [];
  let rest = source;
  const pushText = (text: string) => {
    if (text) tokens.push({ kind: "text", text });
  };
  while (rest) {
    const match = INLINE.exec(rest);
    if (!match || match.index === undefined) break;
    pushText(rest.slice(0, match.index));
    rest = rest.slice(match.index + match[0].length);
    if (match[1] !== undefined) {
      tokens.push({ kind: "code", text: match[2] ?? "" });
    } else if (match[3] !== undefined) {
      tokens.push({ kind: "strong", text: match[3] });
    } else if (match[4] !== undefined) {
      tokens.push({ kind: "strong", text: match[4] });
    } else if (match[5] !== undefined) {
      tokens.push({ kind: "em", text: match[5] });
    } else if (match[6] !== undefined) {
      tokens.push({ kind: "em", text: match[6] });
    } else if (match[7] !== undefined) {
      const href = match[8] ?? "";
      if (isSafeHref(href)) {
        tokens.push({ kind: "link", href, text: match[7] || href });
      } else {
        pushText(match[0]);
      }
    } else if (match[9] !== undefined) {
      tokens.push({ kind: "link", href: match[9], text: match[9] });
    }
  }
  pushText(rest);
  const withBreaks: InlineToken[] = [];
  for (const token of tokens) {
    if (token.kind !== "text") {
      withBreaks.push(token);
      continue;
    }
    const parts = token.text.split("\n");
    parts.forEach((part, position) => {
      if (position > 0) withBreaks.push({ kind: "break" });
      if (part) withBreaks.push({ kind: "text", text: part });
    });
  }
  return withBreaks;
}
