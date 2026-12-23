
using Godot;

public partial class GameOver : Control
{
	public override void _Ready()
	{
		GetNode<Button>("MenuButtons/Restart")
			.Pressed += RestartGame;

		GetNode<Button>("MenuButtons/BackToMenu")
			.Pressed += BackToMenu;
	}

	private void RestartGame()
	{
		GetTree().ChangeSceneToFile(
            "res://scenes/world.tscn"
		);
	}

	private void BackToMenu()
	{
		GetTree().ChangeSceneToFile(
            "res://scenes/MainMenu.tscn"
		);
	}
}
