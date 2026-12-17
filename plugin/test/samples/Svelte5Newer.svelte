<script lang="ts">
	// Syntax from Svelte 5.30 to 5.61
	let count = $state(0);
	let latest = $state.eager(count);
</script>

<button
	// comments between attributes (5.53), even with > or "quotes" in them
	onclick={() => count++}
	/* a block comment
	   over two lines */
	class="primary"
	disabled={count > 9} /* before the end */ >click me</button>

<input // one more
	bind:value={count} />

{#each [1, 2] as n}
	{const doubled = n * 2}
	{let label = `#${n}`}
	<p>{label}: {doubled} {latest}</p>
{/each}

{#snippet row<T>(item: T)}
	<li>{item}</li>
{/snippet}

<a href=//example.com/path>unquoted value with slashes</a>
