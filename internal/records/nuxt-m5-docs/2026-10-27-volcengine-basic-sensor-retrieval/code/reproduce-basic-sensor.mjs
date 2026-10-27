#!/usr/bin/env node

const question = process.argv.slice(2).join(' ').trim() || 'M5Stack Basic 的传感器型号是什么？';
const endpoint = 'https://chat.m5stack.com/chat_stream';

const response = await fetch(endpoint, {
  method: 'POST',
  headers: { 'content-type': 'application/json' },
  body: JSON.stringify({
    message: question,
    history: [{ role: 'user', content: question }],
  }),
});

if (!response.ok || !response.body) {
  throw new Error(`chat_stream HTTP ${response.status}`);
}

const toolQueries = [];
let finalAnswer = '';
let buffer = '';
const reader = response.body.getReader();
const decoder = new TextDecoder();

while (true) {
  const { value, done } = await reader.read();
  if (done) break;
  buffer += decoder.decode(value, { stream: true });

  const lines = buffer.split('\n');
  buffer = lines.pop() || '';

  for (const rawLine of lines) {
    const line = rawLine.trim();
    if (!line.startsWith('data:')) continue;
    const payload = line.slice(5).trim();
    if (!payload || payload === '[DONE]') continue;

    let event;
    try {
      event = JSON.parse(payload);
    } catch {
      continue;
    }

    const query = event?.data?.tool_args;
    if (event?.message === 'status' && query && !toolQueries.includes(query)) {
      toolQueries.push(query);
    }
    if (event?.data?.generated_answer) {
      finalAnswer = event.data.generated_answer;
    }
  }
}

console.log(`QUESTION\n${question}\n`);
console.log(`TOOL_QUERIES\n${toolQueries.join('\n') || '(none)'}\n`);
console.log(`FINAL_ANSWER\n${finalAnswer || '(no final answer)'}`);
