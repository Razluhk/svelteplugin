<div class="card">x</div>

<style lang="css">
	/* a comment
	   over two lines { } */
	@import url(https://example.com/a.css);
	@import 'theme.css';

	.card, #main > p + span ~ a[href^="https"] {
		color: #ff3e00;
		margin: 0 auto -0.5rem 1.5em;
		width: calc(100% - 2 * var(--gap, 8px));
		background: url("img.png") no-repeat, url(data/x.svg);
		font-family: 'Inter', sans-serif !important;
		grid-template-areas:
			'head head'
			'side main';
	}

	a:hover, li:nth-child(2n + 1)::before {
		content: "→";
	}

	:global(body) { margin: 0; }
	.card :global(.title) { font-weight: 700; }

	.nested {
		padding: 1rem;
		&:hover { opacity: 0.8; }
		.child { --size: 2px; }
	}

	@media (max-width: 600px) and (prefers-color-scheme: dark) {
		.card { display: none; }
	}

	@keyframes spin {
		0% { transform: rotate(0deg); }
		100% { transform: rotate(1turn); }
	}
</style>
