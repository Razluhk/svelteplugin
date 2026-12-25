<script lang="ts">
	// A tip calculator with Svelte 5 runes
	let { bill = 40 } = $props();
	let percent = $state(10);
	let tip = $derived(bill * percent / 100);
</script>

<h2>What do I tip?</h2>

<label>
	{percent} percent
	<input type="range" bind:value={percent} max="25" />
</label>

{#if tip > 0}
	<p class="tip">Tip: {tip.toFixed(2)} €</p>
{:else}
	<p>Nothing today</p>
{/if}

<style>
	.tip {
		color: #2e7d32;
		font-weight: bold;
		padding: 0.5rem 1rem;
	}
</style>
