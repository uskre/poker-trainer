# engine.js = prelude + the page's script, with harness.js injected before the closing brace of its block
B=$(cd "$(dirname "$0")" && pwd)
H=${HTML:-$B/../index.html}
{ cat $B/prelude.js
  sed -n '/^<script>$/,/^<\/script>$/p' $H | sed '1d;$d' | sed '$d'
  cat $B/harness.js
  echo '}'
} > $B/work/${ENG:-engine}.js
