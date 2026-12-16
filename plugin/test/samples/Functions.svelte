<script lang="ts">
  // function notThis() { }
  /* const alsoNot = () => 1 */
  let { items = [] } = $props();
  let count = $state(0);
  function increment() { count += 1; }
  export async function load(url: string) { return fetch(url); }
  function* ids() { yield 1; }
  const double = (n: number) => n * 2;
  const shout = async (s) => s.toUpperCase();
  let single = x => x + 1;
  const total = $derived(items.length);
  const link = "https://example.com"; const after = () => 0;
</script>

<!-- {#snippet hidden()} -->
{#snippet row(item)}
  <li>{item}</li>
{/snippet}
<button onclick={increment}>+</button>
