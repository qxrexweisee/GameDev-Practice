
using Godot;

public partial class Main : Node
{
	private GameState _state = GameState.Playing;

	public GameState State => _state;

	public void SetState(GameState newState)
	{
		if (_state == newState)
			return;

		_state = newState;

		switch (_state)
		{
			case GameState.Menu:
				GD.Print("Главное меню");
				break;

			case GameState.Playing:
				GD.Print("Игра началась!");
				break;

			case GameState.GameOver:
				GD.Print("Игра окончена!");

				// Defer scene transition until network processing finishes.
				CallDeferred(nameof(LoadGameOverScene));
				break;
		}
	}

	private void LoadGameOverScene()
	{
		Error result = GetTree().ChangeSceneToFile(
            "res://scenes/GameOver.tscn"
		);

		if (result != Error.Ok)
		{
			GD.PushError(
				$"Не удалось открыть GameOver.tscn: {result}"
			);
		}
		else
		{
			GD.Print("GAME OVER SCENE LOADED");
		}
	}
}
