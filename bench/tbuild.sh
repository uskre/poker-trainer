# T scenarios: prelude + page script + harness_s.js helpers (without its runner) + harness_t.js
B=$(cd "$(dirname "$0")" && pwd)
H=${HTML:-$B/../index.html}
{ cat $B/prelude.js; sed -n '/^<script>$/,/^<\/script>$/p' $H | sed '1d;$d' | sed '$d'; sed '/^(async () => {$/,$d' $B/harness_s.js; cat $B/harness_t.js; echo '}'; } > $B/work/${ENG:-t_new}.js
