import { Fragment, ReactNode, useMemo } from "react";

import { MarkdownBlock, parseInline, parseMarkdown } from "./markdown";

const HEADINGS: Record<number, "h3" | "h4" | "h5" | "h6"> = { 1: "h3", 2: "h4", 3: "h5" };

/**
 * Render a message body as Markdown. Raw HTML is never interpreted: blocks, inline spans and links
 * are turned into React elements, and only http(s), mailto, absolute and in-page links are allowed.
 */

function inline(text: string): ReactNode[] {
  return parseInline(text).map((token, index) => {
    const key = `${token.kind}-${index}`;
    switch (token.kind) {
      case "code":
        return <code key={key} className="md-inline-code">{token.text}</code>;
      case "strong":
        return <strong key={key}>{token.text}</strong>;
      case "em":
        return <em key={key}>{token.text}</em>;
      case "link":
        return (
          <a key={key} href={token.href} target="_blank" rel="noreferrer noopener">
            {token.text}
          </a>
        );
      case "break":
        return <br key={key} />;
      default:
        return <Fragment key={key}>{token.text}</Fragment>;
    }
  });
}

function block(node: MarkdownBlock, index: number): ReactNode {
  switch (node.kind) {
    case "heading": {
      const Tag = HEADINGS[node.level] ?? "h6";
      return <Tag key={index}>{inline(node.text)}</Tag>;
    }
    case "code":
      return (
        <pre key={index} className="md-code" data-language={node.language || undefined}>
          <code>{node.text}</code>
        </pre>
      );
    case "list":
      return node.ordered ? (
        <ol key={index}>{node.items.map((item, position) => <li key={position}>{inline(item)}</li>)}</ol>
      ) : (
        <ul key={index}>{node.items.map((item, position) => <li key={position}>{inline(item)}</li>)}</ul>
      );
    case "quote":
      return <blockquote key={index}>{inline(node.text)}</blockquote>;
    case "table":
      return (
        <table key={index}>
          <thead>
            <tr>{node.header.map((cell, position) => <th key={position}>{inline(cell)}</th>)}</tr>
          </thead>
          <tbody>
            {node.rows.map((row, rowIndex) => (
              <tr key={rowIndex}>
                {row.map((cell, cellIndex) => <td key={cellIndex}>{inline(cell)}</td>)}
              </tr>
            ))}
          </tbody>
        </table>
      );
    case "rule":
      return <hr key={index} />;
    default:
      return <p key={index}>{inline(node.text)}</p>;
  }
}

export function Markdown({ text }: { text: string }) {
  const blocks = useMemo(() => parseMarkdown(text), [text]);
  return <div className="markdown">{blocks.map((node, index) => block(node, index))}</div>;
}
