using Godot;

namespace OctopathGond;

public partial class Example : Node
{
	public override void _Ready()
	{
		if (!ClassDB.CanInstantiate("ExampleClass"))
		{
			GD.PushError("ExampleClass is unavailable. Check that the octopath_gond GDExtension loaded.");
			GetTree().Quit(1);
			return;
		}

		using var example = ClassDB.Instantiate("ExampleClass").AsGodotObject();
		example.Call("print_type", example);
	}
}
