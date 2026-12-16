
using Godot;

public partial class MainMenu : Control
{
	public override void _Ready()
	{
		GetNode<Button>("MenuButtons/StartGame")
			.Pressed += StartGame;

		GetNode<Button>("MenuButtons/Settings")
			.Pressed += OpenSettings;

		GetNode<Button>("MenuButtons/Exit")
			.Pressed += ExitGame;
	}

	private void StartGame()
	{
		GetTree().ChangeSceneToFile(
            "res://scenes/world.tscn"
		);
	}

	private void OpenSettings()
	{
		GD.Print("Настройки");
	}

	private void ExitGame()
	{
		GetTree().Quit();
	}
}
