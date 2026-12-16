<script lang="ts">
	import { fade } from 'svelte/transition';
	import type { Snippet } from 'svelte';

	interface Props { items: string[]; children?: Snippet }
	let { items = [], children }: Props = $props();
	let count = $state(0);
	let raw = $state.raw<number[]>([1_000_000, 0x1F, 2.5e3, 10n]);
	const doubled = $derived.by(() => count * 2);
	const label = `Count: ${count > 1 ? `${count} items` : 'one'}`;
	const re = /[{}"']+/g, half = count / 2;
	const style = { class: 'x', color: 'red' };
	/* a block comment
	   over two lines with { and } inside */
	function close() { if (count) { count = 0; } }
	$effect(() => console.log($page.url, obj.class, ...items));
</script>

<svelte:head><title>Test &amp; more &#169;</title></svelte:head>

<!-- a comment
     over two lines -->
<p>It's {count} &lt; {"}"} and a<b>c</b></p>
<input bind:value={count} on:click|preventDefault={close} disabled />
<br>
<Counter class:active={count > 0} style:color="red" use:tooltip {...rest} transition:fade />
<a href="https://svelte.dev/{count}" title='x {label} y' data-x=plain>link</a>

{#if count > 10}
	<p>big</p>
{:else if count > 5}
	<p>medium</p>
{:else}
	<p>small</p>
{/if}

{#each items as item, i (item)}
	<li>{i}: {item}</li>
{/each}

{#snippet row(item: string)}
	{@render children?.()}
	{@html item}
{/snippet}

<div
	class="multi
	line"
	onclick={() => {
		count += 1;
	}}
>
	text
</div>

<style>
	p { color: red; }
</style>
