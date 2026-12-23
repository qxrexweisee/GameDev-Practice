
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

			GetTree().ChangeSceneToFile(
        		"res://scenes/GameOver.tscn"
			);
			break;
	}
}
}
