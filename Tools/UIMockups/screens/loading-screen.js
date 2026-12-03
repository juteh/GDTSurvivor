// Loading screen (WBP_LoadingScreen), shown by UGDTLoadingScreenSubsystem on every map change. Today: "Loading...".
GDTMockups.screen({
	id: "loading-screen",
	name: "Loading screen",
	html: `
		<div class="screen">
			<div class="kicker">GDT</div>
			<h1 class="title">Survivor</h1>
			<div class="tip"><span class="tip-label">Tip</span>Minerals only count once you bring them back to the base.</div>
			<div class="loading"><span>Loading</span><span class="bar"><i></i><i></i><i></i><i></i><i></i><i></i><i></i><i></i></span></div>
		</div>`,
	structure: `WBP_LoadingScreen (UCommonUserWidget; no input, runs in the movie player)
└ CanvasPanel (black)
  ├ kicker + title, bottom left                .kicker .title
  ├ TextBlock tip (random from a list)         .tip
  └ HorizontalBox bottom right: "LOADING" + 8 Images, lit one after another by a looping animation   .loading
Only widget animations, no Tick logic (the game thread is busy loading).`,
});
