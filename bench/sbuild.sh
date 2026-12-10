# scenario engine: prelude + the page's script + harness_s.js, written to work/$ENG.js
B=$(cd "$(dirname "$0")" && pwd)
H=${HTML:-$B/../index.html}
{ cat $B/prelude.js; sed -n '/^<script>$/,/^<\/script>$/p' $H | sed '1d;$d' | sed '$d'; cat $B/harness_s.js; echo '}'; } > $B/work/${ENG:-s_new}.js
